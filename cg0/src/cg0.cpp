//#include "AUILib.h"
//
//using namespace aui;
//
//int32_t main() {
//  AUI* au = AUI::Create("cg0");
//  UNUSED AWindow* w = au->MainWnd();
//  w->BGColor(0xFF222222);   // dark background
//  w->EnableResize();
//  w->Resize(500, 400);
//  w->DisableResize();
//
//  au->ProcessMessages();
//  delete au;
//  return 0;
//}

//#include "AUILib.h"
//
//using namespace aui;
//
//static AWidget* CloseModalWindow(AWidget* wi, void* d, int32_t, int32_t) {
//  AModalWindow* md = static_cast<AModalWindow*>(d);
//  if (md) {
//    md->CloseModal();
//  }
//  return wi;
//}
//
//static AWidget* OpenModalWindow(AWidget* wi, void* d, int32_t, int32_t) {
//  AModalWindow* md = static_cast<AModalWindow*>(d);
//  if (md) {
//    md->Show();
//  }
//  return wi;
//}
//
//int32_t main() {
//  AUI* au = AUI::Create("modal window example");
//  AWindow* w = au->MainWnd();
//  w->BGColor(0xFF222222);
//  w->EnableResize();
//  w->Resize(300, 200);
//  w->DisableResize();
//
//  AButton* bn = AButton::AttachTo(w, "Open");
//  bn->Move(100, 100);
//  bn->Title("window button");
//  bn->CenterHOnParent();
//  bn->Border(5);
//  // Create a modal window
//  AModalWindow* modal = AModalWindow::AttachTo(w, "Settings");
//  modal->Resize(200, 150);
//  modal->CenterOnParent();
//  modal->Show();
//  bn->SetMouseClickCallback(OpenModalWindow, modal);
//  AButton* okBtn = AButton::AttachTo(modal, "OK");
//  okBtn->Move(100, 100);
//  okBtn->Title("window button");
//  okBtn->Resize(100, 30);
//  okBtn->CenterHOnParent();
//  okBtn->SetMouseClickCallback(CloseModalWindow, modal);
//
//  au->ProcessMessages();
//  delete au;
//  return 0;
//}
#include "AUILib.h"

using namespace aui;

struct ModalDemoState {
  AWindow* wnd = nullptr;
  AModalWindow* modal = nullptr;
  AButton* hideBtn = nullptr;
  AButton* destroyBtn = nullptr;
};

static AWidget* HideModalCallback(AWidget* wi, void* d, int32_t, int32_t);
static AWidget* DestroyModalCallback(AWidget* wi, void* d, int32_t, int32_t);

static AWidget* OpenModalCallback(AWidget* wi, void* d, int32_t, int32_t) {
  ModalDemoState* st = static_cast<ModalDemoState*>(d);
  if(!st || !st->wnd)
    return wi;
  if(!st->modal) { // Recreate only after Destroy or on initial setup.
    st->modal = AModalWindow::AttachTo(st->wnd, "Settings");
    st->modal->Resize(240, 160);
    st->modal->CenterOnParent();
    st->hideBtn = AButton::AttachTo(st->modal, "Hide");
    st->hideBtn->Move(20, 90);
    st->hideBtn->Resize(90, 30);
    st->hideBtn->SetMouseClickCallback(HideModalCallback, st);
    st->destroyBtn = AButton::AttachTo(st->modal, "Destroy");
    st->destroyBtn->Move(125, 90);
    st->destroyBtn->Resize(95, 30);
    st->destroyBtn->SetMouseClickCallback(DestroyModalCallback, st);
  }
  st->modal->Show(); // Always re-assert modal visibility and stack membership.
  return wi;
}

static AWidget* HideModalCallback(AWidget* wi, void* d, int32_t, int32_t) {
  ModalDemoState* st = static_cast<ModalDemoState*>(d);
  if(st && st->modal) {
    st->modal->CloseModal();
  }
  return wi;
}

static AWidget* DestroyModalCallback(AWidget* wi, void* d, int32_t, int32_t) {
  D("destoy handler")
  ModalDemoState* st = static_cast<ModalDemoState*>(d);
  if(st && st->wnd && st->modal) {
    AModalWindow* target = st->modal;
    st->modal = nullptr;
    st->hideBtn = nullptr;
    st->destroyBtn = nullptr;
    target->Modal(false);
    st->wnd->RemoveWidget(target);
  }
  return wi;
}

int32_t main() {
  AUI* au = AUI::Create("modal window example");
  AWindow* w = au->MainWnd();
  w->BGColor(0xFF222222);
  w->EnableResize();
  w->Resize(320, 220);
  w->DisableResize();
  ModalDemoState state { w, nullptr, nullptr, nullptr };
  AButton* openBtn = AButton::AttachTo(w, "Open");
  openBtn->Move(110, 20);
  openBtn->Resize(100, 32);
  openBtn->SetMouseClickCallback(OpenModalCallback, &state);
  // Create the single modal once, then toggle between Hide and Destroy across repeated Open clicks.
  OpenModalCallback(openBtn, &state, 0, 0);
  state.hideBtn->SetMouseClickCallback(HideModalCallback, &state);
  state.destroyBtn->SetMouseClickCallback(DestroyModalCallback, &state);
  au->ProcessMessages();
  state.modal = nullptr;
  state.hideBtn = nullptr;
  state.destroyBtn = nullptr;
  delete au;
  return 0;
}
