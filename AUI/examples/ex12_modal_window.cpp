#include "AUILib.h"

using namespace aui;

static AWidget* CloseModalWindow(AWidget* wi, void* d, int32_t, int32_t) {
  AModalWindow* md = static_cast<AModalWindow*>(d);
  if (md) {
    md->CloseModal();
  }
  return wi;
}

static AWidget* OpenModalWindow(AWidget* wi, void* d, int32_t, int32_t) {
  AModalWindow* md = static_cast<AModalWindow*>(d);
  if (md) {
    md->Show();
  }
  return wi;
}

int32_t main() {
  AUI* au = AUI::Create("modal window example");
  AWindow* w = au->MainWnd();
  w->BGColor(0xFF222222);
  w->EnableResize();
  w->Resize(300, 200);
  w->DisableResize();

  AButton* bn = AButton::AttachTo(w, "Open");
  bn->Move(100, 100);
  bn->Title("window button");
  bn->CenterHOnParent();
  bn->Border(5);
  // Create a modal window
  AModalWindow* modal = AModalWindow::AttachTo(w, "Settings");
  modal->Resize(200, 150);
  modal->CenterOnParent();
  modal->Show();
  bn->SetMouseClickCallback(OpenModalWindow, modal);
  AButton* okBtn = AButton::AttachTo(modal, "OK");
  okBtn->Move(100, 100);
  okBtn->Title("window button");
  okBtn->Resize(100, 30);
  okBtn->CenterHOnParent();
  okBtn->SetMouseClickCallback(CloseModalWindow, modal);

  au->ProcessMessages();
  delete au;
  return 0;
}