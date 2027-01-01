#include "AUILib.h"

using namespace aui;

namespace {

// Tracks callback invocations and target widget lifetimes across deletion tests.
struct DeletionTestState {
  int32_t clickCount = 0;
  int32_t closeCount = 0;
  int32_t destroyClickCount = 0;
  bool destroyedViaCallback = false;
  AWindow* wnd = nullptr;
  AModalWindow* modal = nullptr;
  AButton* okBtn = nullptr;
  AButton* destroyBtn = nullptr;
};

// Destroys the modal window directly from inside its child button click callback.
static AWidget* DestroyModalFromCallback(AWidget* wi, void* d, int32_t, int32_t) {
  DeletionTestState* st = static_cast<DeletionTestState*>(d);
  st->destroyClickCount += 1;
  st->destroyedViaCallback = true;
  AModalWindow* target = st->modal;
  st->modal = nullptr;
  st->okBtn = nullptr;
  st->destroyBtn = nullptr;
  if(target && st->wnd) {
    // Detach modal state before erasing from mWidg so stack/focus pointers stay clean.
    target->Modal(false);
    st->wnd->RemoveWidget(target);
  }
  return wi;
}

// Records a standard click without destroying the modal.
static AWidget* OkModalCallback(AWidget* wi, void* d, int32_t, int32_t) {
  DeletionTestState* st = static_cast<DeletionTestState*>(d);
  st->clickCount += 1;
  return wi;
}

// Records CloseModal callbacks for hide/reopen verification.
static void OnModalClosed(AModalWindow*) {
}

}

// Verifies synchronous RemoveWidget outside event dispatch still destroys immediately.
int32_t test_sync_remove_outside_dispatch(AUI* au) {
  D1("test_sync_remove_outside_dispatch start");
  TEST_ASSERT_NE(au, nullptr, 1);
  AWindow* w = au->MainWnd();
  TEST_ASSERT_NE(w, nullptr, 2);
  ABox* box = ABox::AttachTo(w);
  TEST_ASSERT_NE(box, nullptr, 3);
  w->RemoveWidget(box);
  TEST_ASSERT_EQ(w->FindWidgetAt(10, 10), nullptr, 4);
  D1("test_sync_remove_outside_dispatch passed");
  return 0;
}

// Verifies deleting a modal window from inside its child button click callback
// does not trigger UAF in AWidget::OnMouseUpLeft or leave dangling stack pointers.
int32_t test_deferred_modal_delete_on_click(AUI* au) {
  D1("test_deferred_modal_delete_on_click start");
  TEST_ASSERT_NE(au, nullptr, 1);
  AWindow* w = au->MainWnd();
  TEST_ASSERT_NE(w, nullptr, 2);
  w->EnableResize();
  w->Resize(320, 240);
  w->DisableResize();
  DeletionTestState state;
  state.wnd = w;
  state.modal = AModalWindow::AttachTo(w, "Confirm");
  TEST_ASSERT_NE(state.modal, nullptr, 3);
  state.modal->Resize(220, 150);
  state.modal->CenterOnParent();
  state.okBtn = AButton::AttachTo(state.modal, "OK");
  state.okBtn->Move(15, 80);
  state.okBtn->Resize(80, 30);
  state.okBtn->SetMouseClickCallback(OkModalCallback, &state);
  state.destroyBtn = AButton::AttachTo(state.modal, "Destroy");
  state.destroyBtn->Move(115, 80);
  state.destroyBtn->Resize(90, 30);
  state.destroyBtn->SetMouseClickCallback(DestroyModalFromCallback, &state);
  state.modal->SetCloseCallback(OnModalClosed);
  state.modal->Show();
  TEST_ASSERT_EQ(w->HasModal(), true, 4);
  TEST_ASSERT_EQ(w->TopModal(), state.modal, 5);
  // Click inside destroyBtn via AWindow::MouseClick to exercise dispatch depth + flush.
  int32_t clickX = state.modal->AbsX() + 140;
  int32_t clickY = state.modal->AbsY() + 95;
  w->MouseClick(clickX, clickY);
  TEST_ASSERT_EQ(state.destroyedViaCallback, true, 6);
  TEST_ASSERT_EQ(state.destroyClickCount, 1, 7);
  TEST_ASSERT_EQ(state.modal, nullptr, 8);
  TEST_ASSERT_EQ(w->HasModal(), false, 9);
  TEST_ASSERT_EQ(w->TopModal(), nullptr, 10);
  TEST_ASSERT_EQ(w->FocusedWidget(), nullptr, 11);
  TEST_ASSERT_EQ(w->CapturedWidgetLeft(), nullptr, 12);
  D1("test_deferred_modal_delete_on_click passed");
  return 0;
}

// Verifies direct AWidget::MouseClick on a child inside a modal also defers deletion
// cleanly when the callback removes the ancestor modal.
int32_t test_direct_widget_click_deferred_delete(AUI* au) {
  D1("test_direct_widget_click_deferred_delete start");
  TEST_ASSERT_NE(au, nullptr, 1);
  AWindow* w = au->MainWnd();
  TEST_ASSERT_NE(w, nullptr, 2);
  DeletionTestState state;
  state.wnd = w;
  state.modal = AModalWindow::AttachTo(w, "DirectClick");
  state.modal->Resize(200, 140);
  state.destroyBtn = AButton::AttachTo(state.modal, "Destroy");
  state.destroyBtn->Move(20, 60);
  state.destroyBtn->Resize(80, 30);
  state.destroyBtn->SetMouseClickCallback(DestroyModalFromCallback, &state);
  state.modal->Show();
  // Direct widget click bypasses AWindow::OnMouseRelease and tests AWidget dispatch guard.
  state.destroyBtn->MouseClick(10, 10);
  TEST_ASSERT_EQ(state.destroyedViaCallback, true, 3);
  TEST_ASSERT_EQ(state.modal, nullptr, 4);
  TEST_ASSERT_EQ(w->HasModal(), false, 5);
  D1("test_direct_widget_click_deferred_delete passed");
  return 0;
}

// Verifies hide/reopen cycles do not accumulate widgets or leave stale modal state.
int32_t test_modal_hide_reopen_and_destroy_cycle(AUI* au) {
  D1("test_modal_hide_reopen_and_destroy_cycle start");
  TEST_ASSERT_NE(au, nullptr, 1);
  AWindow* w = au->MainWnd();
  TEST_ASSERT_NE(w, nullptr, 2);
  DeletionTestState state;
  state.wnd = w;
  state.modal = AModalWindow::AttachTo(w, "Cycle");
  state.modal->Resize(200, 140);
  state.okBtn = AButton::AttachTo(state.modal, "OK");
  state.okBtn->Move(20, 60);
  state.okBtn->Resize(80, 30);
  state.okBtn->SetMouseClickCallback(OkModalCallback, &state);
  for(int32_t i = 0; i < 3; ++i) {
    state.modal->Show();
    TEST_ASSERT_EQ(w->HasModal(), true, 3);
    TEST_ASSERT_EQ(w->TopModal(), state.modal, 4);
    int32_t okX = state.modal->AbsX() + 30;
    int32_t okY = state.modal->AbsY() + 75;
    w->MouseClick(okX, okY);
    state.modal->CloseModal();
    TEST_ASSERT_EQ(state.modal->Visible(), false, 5);
    TEST_ASSERT_EQ(w->HasModal(), false, 6);
  }
  TEST_ASSERT_EQ(state.clickCount, 3, 7);
  state.modal->Show();
  state.destroyBtn = AButton::AttachTo(state.modal, "Destroy");
  state.destroyBtn->Move(110, 60);
  state.destroyBtn->Resize(80, 30);
  state.destroyBtn->SetMouseClickCallback(DestroyModalFromCallback, &state);
  int32_t delX = state.modal->AbsX() + 120;
  int32_t delY = state.modal->AbsY() + 75;
  w->MouseClick(delX, delY);
  TEST_ASSERT_EQ(state.modal, nullptr, 8);
  TEST_ASSERT_EQ(w->HasModal(), false, 9);
  D1("test_modal_hide_reopen_and_destroy_cycle passed");
  return 0;
}

int32_t main() {
  UNUSED int32_t testsfailed = 0;
  testsfailed += runTimedTest(test_sync_remove_outside_dispatch, 1);
  testsfailed += runTimedTest(test_deferred_modal_delete_on_click, 1);
  testsfailed += runTimedTest(test_direct_widget_click_deferred_delete, 1);
  testsfailed += runTimedTest(test_modal_hide_reopen_and_destroy_cycle, 1);
  D("Modal deletion test suite complete");
  return testsfailed;
}
