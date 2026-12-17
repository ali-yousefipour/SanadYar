#define NOMINMAX
#include "worker_windows.hpp"
#include "worker_protocol.hpp"
#include <windows.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace sy {
namespace {
constexpr std::size_t ioChunkBytes = 64 * 1024;
constexpr std::uint64_t workerMemoryBytes = 1024ull * 1024 * 1024;
constexpr std::uint64_t workerCpuTime100ns = 10ull * 60 * 10'000'000;
constexpr auto workerWallTime = std::chrono::minutes(15);

class Handle {
public:
    Handle() = default;
    explicit Handle(HANDLE value) : value_(value) {}
    ~Handle() { reset(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    Handle(Handle&& other) noexcept : value_(other.release()) {}
    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) { reset(); value_ = other.release(); }
        return *this;
    }
    HANDLE get() const { return value_; }
    explicit operator bool() const { return value_ && value_ != INVALID_HANDLE_VALUE; }
    HANDLE release() { auto value = value_; value_ = nullptr; return value; }
    void reset(HANDLE value = nullptr) {
        if (*this) CloseHandle(value_);
        value_ = value;
    }
private:
    HANDLE value_{};
};

[[noreturn]] void win32Failure(const char* operation, DWORD code = GetLastError()) {
    throw std::runtime_error(std::string(operation) + " failed (Win32 " + std::to_string(code) + ")");
}

std::wstring executablePath() {
    std::wstring path(32768, L'\0');
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) win32Failure("GetModuleFileNameW");
    path.resize(length);
    return path;
}

std::wstring quoteArgument(std::wstring_view value) {
    std::wstring result(1, L'"');
    std::size_t slashes = 0;
    for (const wchar_t c : value) {
        if (c == L'\\') { ++slashes; continue; }
        if (c == L'"') {
            result.append(slashes * 2 + 1, L'\\');
            result.push_back(c);
            slashes = 0;
            continue;
        }
        result.append(slashes, L'\\');
        slashes = 0;
        result.push_back(c);
    }
    result.append(slashes * 2, L'\\');
    result.push_back(L'"');
    return result;
}

void writeAll(HANDLE pipe, std::span<const std::uint8_t> bytes) {
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto count = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - offset, 1024 * 1024));
        DWORD written = 0;
        if (!WriteFile(pipe, bytes.data() + offset, count, &written, nullptr) || !written)
            win32Failure("WriteFile(worker pipe)");
        offset += written;
    }
}

std::uint32_t payloadU32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4) throw std::runtime_error("Invalid worker progress frame");
    return std::uint32_t(bytes[offset]) | (std::uint32_t(bytes[offset + 1]) << 8) |
           (std::uint32_t(bytes[offset + 2]) << 16) | (std::uint32_t(bytes[offset + 3]) << 24);
}

void configureJob(HANDLE job) {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE |
        JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_JOB_MEMORY |
        JOB_OBJECT_LIMIT_ACTIVE_PROCESS | JOB_OBJECT_LIMIT_PROCESS_TIME | JOB_OBJECT_LIMIT_JOB_TIME;
    limits.BasicLimitInformation.ActiveProcessLimit = 1;
    limits.BasicLimitInformation.PerProcessUserTimeLimit.QuadPart = static_cast<LONGLONG>(workerCpuTime100ns);
    limits.BasicLimitInformation.PerJobUserTimeLimit.QuadPart = static_cast<LONGLONG>(workerCpuTime100ns);
    limits.ProcessMemoryLimit = static_cast<SIZE_T>(workerMemoryBytes);
    limits.JobMemoryLimit = static_cast<SIZE_T>(workerMemoryBytes);
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        win32Failure("SetInformationJobObject(resource limits)");

    JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cpu{};
    cpu.ControlFlags = JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
    cpu.CpuRate = 5000; // Configure a 50 percent hard CPU rate; an enclosing job can impose a tighter cap.
    if (!SetInformationJobObject(job, JobObjectCpuRateControlInformation, &cpu, sizeof(cpu)))
        win32Failure("SetInformationJobObject(CPU limit)");
}

void handleFrames(worker::FrameParser& parser, std::optional<Document>& document,
                  std::string& childError, const AnalysisControl& control) {
    worker::Frame frame;
    while (parser.next(frame)) {
        if (document) throw std::runtime_error("Worker sent data after its result");
        switch (frame.type) {
        case worker::FrameType::progress:
            if (frame.payload.size() != 8) throw std::runtime_error("Invalid worker progress frame");
            control.notify(payloadU32(frame.payload, 0), payloadU32(frame.payload, 4));
            control.checkpoint();
            break;
        case worker::FrameType::result:
            if (document || !childError.empty()) throw std::runtime_error("Duplicate or conflicting worker result");
            document = worker::decodeDocument(frame.payload);
            break;
        case worker::FrameType::error:
            if (frame.payload.empty() || frame.payload.size() > 4096 || document)
                throw std::runtime_error("Invalid worker error frame");
            childError.assign(reinterpret_cast<const char*>(frame.payload.data()), frame.payload.size());
            break;
        default:
            throw std::runtime_error("Unexpected worker frame");
        }
    }
}
} // namespace

Document inspectIsolated(const std::filesystem::path& input, const std::filesystem::path& tessdata,
                         const std::filesystem::path& model, const AnalysisControl& control) {
    control.checkpoint();
    if (input.empty()) throw std::runtime_error("Input path is empty");
    // The worker has the application directory as its working directory. Resolve caller paths
    // before process creation so relative CLI input, tessdata, and model paths keep their meaning.
    const auto requestInput = std::filesystem::absolute(input);
    const auto requestTessdata = tessdata.empty() ? std::filesystem::path{} : std::filesystem::absolute(tessdata);
    const auto requestModel = model.empty() ? std::filesystem::path{} : std::filesystem::absolute(model);
    const auto appPath = std::filesystem::path(executablePath());
    const auto workerPath = appPath.parent_path() / L"SanadYar-worker.exe";
    const auto workingDirectory = appPath.parent_path();
    if (!std::filesystem::exists(workerPath)) throw std::runtime_error("SanadYar worker executable is missing");

    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE childInputRaw = nullptr, parentInputRaw = nullptr;
    if (!CreatePipe(&childInputRaw, &parentInputRaw, &security, 0)) win32Failure("CreatePipe(stdin)");
    Handle childInput(childInputRaw), parentInput(parentInputRaw);
    if (!SetHandleInformation(parentInput.get(), HANDLE_FLAG_INHERIT, 0)) win32Failure("SetHandleInformation(stdin)");

    HANDLE parentOutputRaw = nullptr, childOutputRaw = nullptr;
    if (!CreatePipe(&parentOutputRaw, &childOutputRaw, &security, 0)) win32Failure("CreatePipe(stdout)");
    Handle parentOutput(parentOutputRaw), childOutput(childOutputRaw);
    if (!SetHandleInformation(parentOutput.get(), HANDLE_FLAG_INHERIT, 0)) win32Failure("SetHandleInformation(stdout)");

    Handle job(CreateJobObjectW(nullptr, nullptr));
    if (!job) win32Failure("CreateJobObjectW");
    configureJob(job.get());

    SIZE_T attributesBytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributesBytes);
    std::vector<std::byte> attributesStorage(attributesBytes);
    auto attributes = reinterpret_cast<PPROC_THREAD_ATTRIBUTE_LIST>(attributesStorage.data());
    if (!InitializeProcThreadAttributeList(attributes, 1, 0, &attributesBytes))
        win32Failure("InitializeProcThreadAttributeList");
    struct AttributeCleanup {
        PPROC_THREAD_ATTRIBUTE_LIST value;
        ~AttributeCleanup() { if (value) DeleteProcThreadAttributeList(value); }
    } cleanup{attributes};
    HANDLE inheritedHandles[]{childInput.get(), childOutput.get()};
    if (!UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   inheritedHandles, sizeof(inheritedHandles), nullptr, nullptr))
        win32Failure("UpdateProcThreadAttribute(handle list)");

    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = childInput.get();
    startup.StartupInfo.hStdOutput = childOutput.get();
    startup.StartupInfo.hStdError = childOutput.get();
    startup.lpAttributeList = attributes;
    auto command = quoteArgument(workerPath.wstring()) + L" --worker";
    PROCESS_INFORMATION processInfo{};
    const DWORD creationFlags = EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED | CREATE_NO_WINDOW;
    if (!CreateProcessW(workerPath.c_str(), command.data(), nullptr, nullptr, TRUE, creationFlags,
                        nullptr, workingDirectory.c_str(), &startup.StartupInfo, &processInfo))
        win32Failure("CreateProcessW(worker)");
    Handle process(processInfo.hProcess), thread(processInfo.hThread);
    childInput.reset();
    childOutput.reset();
    if (!AssignProcessToJobObject(job.get(), process.get())) {
        const auto error = GetLastError();
        TerminateProcess(process.get(), error);
        win32Failure("AssignProcessToJobObject", error);
    }
    if (ResumeThread(thread.get()) == static_cast<DWORD>(-1)) {
        const auto error = GetLastError();
        TerminateJobObject(job.get(), error);
        win32Failure("ResumeThread", error);
    }
    thread.reset();

    try {
        const auto requestPayload = worker::encodeRequest({requestInput, requestTessdata, requestModel});
        const auto requestFrame = worker::encodeFrame(worker::FrameType::request, requestPayload);
        writeAll(parentInput.get(), requestFrame);
        parentInput.reset();

        worker::FrameParser parser;
        std::optional<Document> document;
        std::string childError;
        std::uint64_t totalReceived = 0;
        const auto deadline = std::chrono::steady_clock::now() + workerWallTime;
        bool pipeClosed = false, processExited = false;
        while (!pipeClosed || !processExited) {
            if (control.stop.stop_requested()) {
                TerminateJobObject(job.get(), ERROR_CANCELLED);
                WaitForSingleObject(process.get(), 5000);
                throw AnalysisCancelled();
            }
            if (std::chrono::steady_clock::now() >= deadline) {
                TerminateJobObject(job.get(), ERROR_TIMEOUT);
                WaitForSingleObject(process.get(), 5000);
                throw std::runtime_error("Document analysis worker exceeded the 15 minute wall-time limit");
            }

            DWORD available = 0;
            if (!pipeClosed && !PeekNamedPipe(parentOutput.get(), nullptr, 0, nullptr, &available, nullptr)) {
                const auto error = GetLastError();
                if (error == ERROR_BROKEN_PIPE) pipeClosed = true;
                else win32Failure("PeekNamedPipe", error);
            }
            if (!pipeClosed && available) {
                std::vector<std::uint8_t> chunk(std::min<std::size_t>(available, ioChunkBytes));
                DWORD read = 0;
                if (!ReadFile(parentOutput.get(), chunk.data(), static_cast<DWORD>(chunk.size()), &read, nullptr)) {
                    const auto error = GetLastError();
                    if (error == ERROR_BROKEN_PIPE) { pipeClosed = true; continue; }
                    win32Failure("ReadFile(worker pipe)", error);
                }
                if (read) {
                    chunk.resize(read);
                    constexpr std::uint64_t maxResponseBytes = worker::maxFramePayload + 1024 * 1024;
                    if (chunk.size() > maxResponseBytes - std::min(maxResponseBytes, totalReceived))
                        throw std::runtime_error("Worker output exceeded its total size limit");
                    totalReceived += chunk.size();
                    parser.feed(chunk);
                    handleFrames(parser, document, childError, control);
                    continue;
                }
            }
            const auto wait = WaitForSingleObject(process.get(), 50);
            if (wait == WAIT_OBJECT_0) processExited = true;
            else if (wait == WAIT_FAILED) win32Failure("WaitForSingleObject(worker)");
        }
        parser.finish();
        DWORD exitCode = 0;
        if (!GetExitCodeProcess(process.get(), &exitCode)) win32Failure("GetExitCodeProcess");
        if (!childError.empty()) throw std::runtime_error(childError);
        if (exitCode != 0) throw std::runtime_error("Document analysis worker exited with code " + std::to_string(exitCode));
        if (!document) throw std::runtime_error("Document analysis worker returned no result");
        control.checkpoint();
        return std::move(*document);
    } catch (...) {
        TerminateJobObject(job.get(), ERROR_PROCESS_ABORTED);
        WaitForSingleObject(process.get(), 5000);
        throw;
    }
}
} // namespace sy
