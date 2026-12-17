#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <winrt/base.h>
#include "document.hpp"
#include <algorithm>
#include <memory>
#include <thread>
#include <string>
#include <stdexcept>
#include <iterator>
#include "worker_windows.hpp"
namespace {
constexpr int OPEN=100,SAVE=101,PAGE=102,OVERLAY=103;
constexpr UINT DONE=WM_APP+1,PROGRESS=WM_APP+2;
HWND openBtn,saveBtn,combo,overlay,status,detail;HFONT font;bool busy=false;
std::unique_ptr<sy::Document> result;
std::stop_source analysisStop;
std::wstring wstr(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);std::wstring o(n,L'\0');if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),o.data(),n);return o;}
std::filesystem::path appdir(){std::wstring buf(32768,L'\0');auto n=GetModuleFileNameW(nullptr,buf.data(),DWORD(buf.size()));if(!n||n>=buf.size())throw std::runtime_error("Executable path unavailable");buf.resize(n);return std::filesystem::path(buf).parent_path();}
std::filesystem::path file(HWND parent,bool save){
 wchar_t name[32768]{};OPENFILENAMEW of{sizeof(of)};of.hwndOwner=parent;of.lpstrFile=name;of.nMaxFile=DWORD(std::size(name));of.lpstrFilter=save?L"HTML report (*.html)\0*.html\0\0":L"Documents (*.pdf;*.jpg;*.jpeg;*.png;*.tif;*.tiff)\0*.pdf;*.jpg;*.jpeg;*.png;*.tif;*.tiff\0\0";of.lpstrDefExt=save?L"html":nullptr;of.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))return name;return {};
}
struct Outcome{std::unique_ptr<sy::Document> doc;std::wstring error;};
size_t pageIndex(){int p=int(SendMessageW(combo,CB_GETCURSEL,0,0));return p<0?0:size_t(p);}
void show(HWND w){
 if(!result)return;auto i=pageIndex();if(i>=result->pages.size())return;auto& p=result->pages[i];
 std::wstring s=L"SHA-256: "+wstr(result->hash)+L"\r\n"+(p.evaluable?L"ناحیه‌های قابل مقایسه یافت شد":L"شواهد کافی برای ارزیابی وجود ندارد")+L"\r\nتعداد نشانگرها: "+std::to_wstring(p.regions.size())+L"\r\n";
 for(auto& n:result->notes)s+=wstr(n)+L"\r\n";for(auto& n:p.notes)s+=wstr(n)+L"\r\n";
 for(auto& r:p.regions)s+=wstr(r.engine)+L" — x="+std::to_wstring(r.x)+L", y="+std::to_wstring(r.y)+L"\r\n";
 if(i<result->ocr.size())s+=L"\r\nمتن OCR (نیازمند بازبینی):\r\n"+wstr(result->ocr[i]);
 SetWindowTextW(detail,s.c_str());InvalidateRect(w,nullptr,FALSE);
}
void start(HWND w){
 auto path=file(w,false);if(path.empty())return;
 busy=true;analysisStop=std::stop_source{};result.reset();SetWindowTextW(openBtn,L"لغو تحلیل");EnableWindow(openBtn,TRUE);EnableWindow(saveBtn,FALSE);EnableWindow(combo,FALSE);SendMessageW(combo,CB_RESETCONTENT,0,0);SetWindowTextW(status,L"در حال آماده‌سازی سند…");SetWindowTextW(detail,L"");InvalidateRect(w,nullptr,TRUE);
 try{std::thread([w,path=std::move(path),token=analysisStop.get_token()]{
  auto o=std::make_unique<Outcome>();
  try{
   struct Apartment {Apartment(){winrt::init_apartment();}~Apartment(){winrt::uninit_apartment();}} apartment;
   sy::AnalysisControl control{token,[w](unsigned completed,unsigned total){PostMessageW(w,PROGRESS,WPARAM(completed),LPARAM(total));}};
   o->doc=std::make_unique<sy::Document>(sy::inspectIsolated(path,appdir()/L"tessdata",{},control));
  }
  catch(const sy::AnalysisCancelled&){o->error=L"تحلیل لغو شد؛ نتیجه ناقص ذخیره نمی‌شود." ;}
  catch(const winrt::hresult_error& e){o->error=e.message().c_str();}
  catch(const std::exception& e){o->error=wstr(e.what());}
  catch(...){o->error=L"خطای ناشناخته در تحلیل";}
  auto raw=o.release();if(!PostMessageW(w,DONE,0,reinterpret_cast<LPARAM>(raw)))delete raw;
 }).detach();}
 catch(const std::exception& e){busy=false;SetWindowTextW(openBtn,L"باز کردن مدرک");SetWindowTextW(status,wstr(e.what()).c_str());}
}
void cancelAnalysis(){
 if(busy){analysisStop.request_stop();EnableWindow(openBtn,FALSE);SetWindowTextW(status,L"درخواست لغو ثبت شد؛ در نخستین نقطه امن متوقف می‌شود.");}
}
HWND control(HWND w,const wchar_t* cls,const wchar_t* title,DWORD style,int id,DWORD ex=0){
 auto h=CreateWindowExW(ex,cls,title,WS_CHILD|WS_VISIBLE|style,0,0,0,0,w,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);SendMessageW(h,WM_SETFONT,WPARAM(font),TRUE);return h;
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:
  font=CreateFontW(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
  openBtn=control(w,L"BUTTON",L"باز کردن مدرک",BS_PUSHBUTTON,OPEN);
  saveBtn=control(w,L"BUTTON",L"ذخیره گزارش",BS_PUSHBUTTON,SAVE);
  combo=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,PAGE);
  overlay=control(w,L"BUTTON",L"نمایش نواحی مشکوک",BS_AUTOCHECKBOX,OVERLAY);
  SendMessageW(overlay,BM_SETCHECK,BST_CHECKED,0);EnableWindow(saveBtn,FALSE);EnableWindow(combo,FALSE);
  status=control(w,L"STATIC",L"سند را انتخاب کنید. نتیجه صرفاً نشانگر فنی است، نه حکم جعل.",SS_RIGHT,0,WS_EX_RTLREADING);
  detail=control(w,L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|ES_RIGHT,0,WS_EX_CLIENTEDGE|WS_EX_RTLREADING);return 0;
 case WM_GETMINMAXINFO:{auto m=reinterpret_cast<MINMAXINFO*>(lp);m->ptMinTrackSize={760,520};return 0;}
 case WM_SIZE:{int x=LOWORD(lp),y=HIWORD(lp),side=std::min(350,x/3);
  MoveWindow(openBtn,x-160,12,148,34,TRUE);MoveWindow(saveBtn,x-315,12,145,34,TRUE);MoveWindow(combo,12,12,100,200,TRUE);MoveWindow(overlay,125,12,210,34,TRUE);MoveWindow(status,12,55,x-24,28,TRUE);
  MoveWindow(detail,x-side-12,94,side,y-106,TRUE);InvalidateRect(w,nullptr,TRUE);return 0;}
 case WM_COMMAND:
  if(LOWORD(wp)==OPEN){if(busy)cancelAnalysis();else start(w);return 0;}
  if(LOWORD(wp)==SAVE&&result){auto p=file(w,true);if(!p.empty())try{sy::saveReport(p,sy::report(*result));MessageBoxW(w,L"گزارش ذخیره شد.",L"سندیار",MB_OK);}catch(const std::exception& e){MessageBoxW(w,wstr(e.what()).c_str(),L"خطا",MB_ICONERROR);}return 0;}
  if(LOWORD(wp)==PAGE&&HIWORD(wp)==CBN_SELCHANGE){show(w);return 0;}
  if(LOWORD(wp)==OVERLAY){InvalidateRect(w,nullptr,TRUE);return 0;}
  break;
 case PROGRESS:{
  if(busy&&!analysisStop.stop_requested()&&lp>0){
   auto s=L"صفحات تکمیل‌شده: "+std::to_wstring(wp)+L" از "+std::to_wstring(lp)+L" ("+std::to_wstring(wp*100/static_cast<unsigned long long>(lp))+L"٪)";
   SetWindowTextW(status,s.c_str());
  }return 0;}
 case DONE:{
  std::unique_ptr<Outcome> o(reinterpret_cast<Outcome*>(lp));
  if(analysisStop.stop_requested()){o->doc.reset();o->error=L"تحلیل لغو شد؛ نتیجه ناقص ذخیره نمی‌شود.";}
  busy=false;SetWindowTextW(openBtn,L"باز کردن مدرک");EnableWindow(openBtn,TRUE);
  if(!o->doc){SetWindowTextW(status,o->error.c_str());return 0;}
  result=std::move(o->doc);SendMessageW(combo,CB_RESETCONTENT,0,0);
  for(size_t i=0;i<result->pages.size();++i){auto s=L"صفحه "+std::to_wstring(i+1);SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));}
  SendMessageW(combo,CB_SETCURSEL,0,0);EnableWindow(combo,TRUE);EnableWindow(saveBtn,TRUE);SetWindowTextW(status,L"تحلیل پایان یافت — اصالت یا جعل قطعی از این نتیجه قابل استنتاج نیست.");show(w);return 0;}
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT rc;GetClientRect(w,&rc);int side=std::min(350,int(rc.right)/3);RECT view={12,94,rc.right-side-24,rc.bottom-12};FillRect(dc,&view,(HBRUSH)(COLOR_BTNFACE+1));
  if(result&&pageIndex()<result->previews.size()){
   auto& im=result->previews[pageIndex()];auto& p=result->pages[pageIndex()];double sc=std::min(double(view.right-view.left)/im.w,double(view.bottom-view.top)/im.h);int dw=int(im.w*sc),dh=int(im.h*sc),x=view.left+(view.right-view.left-dw)/2,y=view.top+(view.bottom-view.top-dh)/2;
   if(dw>0&&dh>0){std::vector<uint32_t> bgra(size_t(im.w)*im.h);for(size_t i=0;i<bgra.size();++i)bgra[i]=(uint32_t(im.rgb[3*i])<<16)|(uint32_t(im.rgb[3*i+1])<<8)|im.rgb[3*i+2];BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=im.w;bi.bmiHeader.biHeight=-im.h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;SetStretchBltMode(dc,HALFTONE);StretchDIBits(dc,x,y,dw,dh,0,0,im.w,im.h,bgra.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
    if(SendMessageW(overlay,BM_GETCHECK,0,0)==BST_CHECKED){auto pen=CreatePen(PS_SOLID,2,RGB(195,40,40));auto oldP=SelectObject(dc,pen),oldB=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));for(auto& r:p.regions)Rectangle(dc,x+int(double(r.x)*dw/p.width),y+int(double(r.y)*dh/p.height),x+int(double(r.x+r.w)*dw/p.width),y+int(double(r.y+r.h)*dh/p.height));SelectObject(dc,oldP);SelectObject(dc,oldB);DeleteObject(pen);}
   }
  }EndPaint(w,&ps);return 0;}
 case WM_CLOSE:if(busy){cancelAnalysis();return 0;}DestroyWindow(w);return 0;
 case WM_DESTROY:DeleteObject(font);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int show){
 SetProcessDPIAware();WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=h;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);c.lpszClassName=L"SanadYarMain";if(!RegisterClassW(&c))return 1;
 auto w=CreateWindowExW(0,c.lpszClassName,L"سندیار | تحلیل اصالت اسناد",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1050,760,nullptr,nullptr,h,nullptr);if(!w)return 1;ShowWindow(w,show);MSG m;while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return int(m.wParam);
}
