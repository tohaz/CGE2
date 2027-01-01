#include "AUILib.h"

namespace aui {
  class AWidget;

  void AWindow::RemoveModal(AWidget* widget) {
    auto it = std::find(mModalStack.begin(), mModalStack.end(), widget);
    if(it != mModalStack.end()) {
      (*it)->mIsModal = false;
      mModalStack.erase(it);
// Optionally restore focus if this was the top
      if(mModalStack.empty()) {
        FocusedWidget(nullptr);
      }
      else {
// Similar focus restoration as in PopModal
        AWidget* newTop = mModalStack.back();
        if(newTop->Focusable())
          FocusedWidget(newTop);
        else {
          AWidget* focusable = newTop->FindFirstFocusable();
          if(focusable)
            FocusedWidget(focusable);
          else
            FocusedWidget(newTop);
        }
      }
      RequestRedraw();
    }
  }

  void AWindow::PopModal() {
    D("modal size {}", mModalStack.size())
    if(mModalStack.empty())
      return;
    AWidget* top = mModalStack.back();
    top->mIsModal = false;
    mModalStack.pop_back();
// Restore focus
    if(!mModalStack.empty()) {
      AWidget* newTop = mModalStack.back();
      if(newTop->Focusable()) {
        FocusedWidget(newTop);
      }
      else {
        AWidget* focusable = newTop->FindFirstFocusable();
        if(focusable)
          FocusedWidget(focusable);
        else
          FocusedWidget(newTop);
      }
    }
    else {
      FocusedWidget(nullptr);// no modal, focus goes to nothing (or a default widget)
    }
    RequestRedraw();
  }

  void AWindow::PushModal(AWidget* widget) {
    if(!widget)
      return;
// Ensure widget is attached to this window
    if(widget->Wnd() != this) {
      E("Cannot push modal: widget not attached to this window");
      return;
    }
// Remove if already in stack (so it moves to top)
    auto it = std::find(mModalStack.begin(), mModalStack.end(), widget);
    if(it != mModalStack.end())
      mModalStack.erase(it);
    widget->mIsModal = true;
    mModalStack.push_back(widget);
// Transfer focus to the new modal
    if(widget->Focusable()) {
      FocusedWidget(widget);
    }
    else {
      AWidget* focusable = widget->FindFirstFocusable();
      if(focusable)
        FocusedWidget(focusable);
      else
        FocusedWidget(widget);// fallback
    }
    RequestRedraw();
  }

  std::pair<int32_t, int32_t> CalculateCoordsRotatedFull(int32_t x, int32_t y, uint32_t sizeX, uint32_t sizeY,
      double angle) {
    if(std::abs(angle) < 1e-9) {
      return {static_cast<int32_t>(x), static_cast<int32_t>(y)};
    }
    double halfW = static_cast<double>(sizeX) / 2.0;
    double halfH = static_cast<double>(sizeY) / 2.0;
    double dx = x - halfW;
    double dy = y - halfH;
    double radians = -angle * (M_PI / 180.0);
    double cosA = std::cos(radians);
    double sinA = std::sin(radians);
    double rx = dx * cosA - dy * sinA + halfW;
    double ry = dx * sinA + dy * cosA + halfH;
    return {static_cast<int32_t>(std::round(rx)), static_cast<int32_t>(std::round(ry))};
  }

  AWindow::AWindow() {
    D2()
    mSizeX = AUI_DEFAULT_WINDOW_SZX;
    mSizeY = AUI_DEFAULT_WINDOW_SZY;
    mAUI = nullptr;
  }

  AWindow* AWindow::AttachTo(UNUSED AUI* au, UNUSED const std::string& title) {
    return AttachTo(au, title, au->MainBackendType());
  }

  AWindow* AWindow::AttachTo(UNUSED AUI* au, UNUSED const std::string& title, UNUSED AUIWindowType type) {
    D2("starts")
    AWindow* w = nullptr;
    switch(type) {
      case AUIWindowType::Wayland:
        D2("creating Wayland main window")
        w = new WaylandWindowContext(au);
        w->Type(AUIWindowType::Wayland);
        break;
      case AUIWindowType::X11:
        w = new XCBWindowContext(au);
        w->Type(AUIWindowType::X11);
        break;
      default:
        E("invalid window type")
        break;
    }
    au->RegisterWindow(w->NativeWindowId(), std::unique_ptr<AWindow>(w));
    w->Title(title);
    w->BackendCursor(AUICursorType::Default);
    return w;
  }

  void AWindow::Draw(void* buf) {
    uint32_t* buffer = static_cast<uint32_t*>(buf);
//    FillRect(buffer, mSizeX, 0, 0, mSizeX, mSizeY, mBGColor);
    for(auto& widget : mWidg) {
      if(!widget->Visible() || widget->Modal())
        continue;
      widget->EnsureContentUpToDate();
      widget->EnsureOverlayUpToDate();
      widget->Composite(buffer, mSizeX, mSizeY, widget->X(), widget->Y(), widget->Angle(), 0, 0,
          static_cast<int32_t>(mSizeX), static_cast<int32_t>(mSizeY));
    }
    for(auto* modal : mModalStack) {
      if(!modal->Visible())
        continue;
      modal->EnsureContentUpToDate();
      modal->EnsureOverlayUpToDate();
// Use absolute position for modal (it may be nested)
      modal->Composite(buffer, mSizeX, mSizeY, modal->AbsX(), modal->AbsY(), modal->Angle(), 0, 0,
          static_cast<int32_t>(mSizeX), static_cast<int32_t>(mSizeY));
    }
  }

  void AWindow::AddWidget(UNUSED std::unique_ptr<AWidget> widg) {
    if(widg) {
      widg.get()->Wnd(this);
      mWidg.push_back(std::move(widg));
    }
    else {
      E("Attempted to add a null widget to the window");
    }
  }

  void AWindow::Title(const std::string& title) {
    mTitle = title;
    BackendTitle(title);
  }

  bool AWindow::Close() {
    mClosing = true;
    if(mAUI->MainWnd() == this) {
      mAUI->ExitAUI();
      return true;
    }
    if(mType == AUIWindowType::Wayland) {
      D1("closing Wayland window")
      WaylandWindowContext* ctx = static_cast<WaylandWindowContext*>(this);
      uint64_t windowId = ctx->NativeWindowId();
      return mAUI->WaylandUnregisterWindow(windowId);
    }
    if(mType == AUIWindowType::X11) {
      D1("closing XCB window")
      XCBWindowContext* ctx = static_cast<XCBWindowContext*>(this);
      uint64_t windowId = ctx->NativeWindowId();
      return mAUI->XCBUnregisterWindow(windowId);
    }
    else {
      E("unknown window type")
    }
    return false;
  }

  int32_t AWindow::FindFreeBufferIndex() const {
    for(size_t i = 0; i < AUI_NUM_BUFFERS; ++i) {
      if(!mBuffers[i]->isBusy) {
        D3("found free buffer{}", i)
        return SafeINT32(i);
      }
    }
    D2("all buffers busy")
    return -1;
  }

  void AWindow::EnginePtr(AUI* au) {
    if(au != nullptr) {
      mAUI = au;
    }
    else {
      E("null reference passed")
    }
  }

  void AWindow::Type(AUIWindowType t) {
    mType = t;
  }

  AUI* AWindow::EnginePtr() {
    if(mAUI != nullptr)
      return mAUI;
    else {
      E("null reference")
    }
  }

  void AWindow::EnableResize() {
    if(mResize) {
      E("resize is already enabled")
    }
    mResize = true;
    BackendEnableResize();
  }

  void AWindow::DisableResize() {
    D2()
    if(!mResize) {
      E("resize is already disabled")
    }
    mResize = false;
    BackendDisableResize();
  }

  void AWindow::Resize(uint32_t x, uint32_t y) {
    if(!mResize) {
      E("Window resizing is disabled by default. Call EnableResize()")
    }
    BackendResize(x, y);
    LayoutUpdate();
  }

  void AWindow::Move(int32_t x, int32_t y) {
    BackendMove(x, y);
  }

  void AWindow::OnMousePressModal(UNUSED int32_t x, UNUSED int32_t y, UNUSED uint32_t button) {
    if(mModalStack.empty()) // Guard against empty modal stack on re-open.
      return;
    AWidget* top = mModalStack.back(); // Route press to the active top modal.
    if(!top || !top->Visible() || !top->Enabled()) // Skip inactive modal.
      return;
    ++mDispatchDepth; // Increment dispatch depth for modal press routing.
    auto [localX, localY] = top->ToLocalCoords(x, y); // Convert window coords to modal space.
    AWidget* consumed = nullptr;
    switch(button) {
      case BTN_LEFT:
        consumed = top->OnMouseDownLeft(localX, localY); // Dispatch left press through modal subtree.
        break;
      case BTN_RIGHT:
        consumed = top->OnMouseDownRight(localX, localY); // Dispatch right press through modal subtree.
        break;
      case BTN_MIDDLE:
        consumed = top->OnMouseDownMiddle(localX, localY); // Dispatch middle press through modal subtree.
        break;
      default:
        consumed = top->OnMouseDownOther(localX, localY, button); // Dispatch extra button press.
        break;
    }
    if(consumed) {
      if(consumed->Focusable()) // Focus interactive child if focusable.
        FocusedWidget(consumed);
      else if(top->Focusable()) // Fallback to modal focus.
        FocusedWidget(top);
      if(consumed->MouseLeftReleaseRequired() || consumed->IsPressedLeft()) // Capture for release/click.
        mCapturedWidgetLeft = consumed;
    }
    --mDispatchDepth; // Decrement dispatch depth after modal press.
    if(mDispatchDepth == 0) { // Flush deferred deletes only at outermost frame.
      FlushDeferredDeletes();
    }
  }

  void AWindow::OnMousePressDefault(int32_t x, int32_t y, UNUSED uint32_t button) {
    if(mActiveDropDown && ProcessDropdown(x, y)) {
      return;// event consumed by closing dropdown
    }
    if(!mModalStack.empty()) {
      D2("taking modal path")
      OnMousePressModal(x, y, button);
      return;
    }
    switch(button) {
      case BTN_LEFT: {
        D2("========= BTN_LEFT press")
// Clear stale capture before running hit tests
        mCapturedWidgetLeft = nullptr;
        for(auto it = mWidg.rbegin(); it != mWidg.rend(); ++it) {
          AWidget* wid = it->get();
          if(!wid->Visible() || !wid->Enabled())
            continue;
          D2("trying widget {}", wid->Text());
          int32_t relX = x - wid->X();
          int32_t relY = y - wid->Y();
          auto [localX, localY] = CalculateCoordsRotatedFull(relX, relY, wid->SizeX(), wid->SizeY(), wid->Angle());
          bool inBounds = (localX >= 0 && localX < SafeINT32(wid->SizeX()) && localY >= 0
              && localY < SafeINT32(wid->SizeY()));
          if(inBounds || !wid->ClipChildrenHitbox()) {
            D2("trying widget {} handler", wid->Text());
// Dispatch down tree
            AWidget* cons = wid->OnMouseDownLeft(localX, localY);
// 1. A child widget explicitly consumed the event
            if(cons != nullptr) {
              D2("widget consumed event: {}", cons->Text());
              if(cons->Focusable()) {
                FocusedWidget(cons);
              }
              else
                if(wid->Focusable()) {
                  FocusedWidget(wid);
                }
// Direct capture on consumption avoids state timing bugs
              mCapturedWidgetLeft = cons;
              break;// Stop Z-order iteration
            }
// 2. Top-level widget consumes mouse events over its bounds
            if(inBounds && wid->ConsumesMouseEvents()) {
              D2("widget consumes mouse events over its geometry, stop");
              if(wid->Focusable()) {
                FocusedWidget(wid);
              }
              mCapturedWidgetLeft = wid;
              break;// Stop Z-order iteration
            }
          }
          D2("widget did NOT consume event");
        }
        D2("xxxxxxx loop through widgets ends");
        break;
      }
      default:
        D("unhandled button press")
        break;
    }
  }

  void AWindow::OnMousePress(int32_t x, int32_t y, UNUSED uint32_t button) {
    D2("===incoming x {} y {} button {}", x, y, button);
    ++mDispatchDepth; // Enter dispatch scope: defer widget destruction until unwind.
    if(mMousePressCallback) {
      mMousePressCallback(this, mMousePressCallbackData, x, y, button);
    }
    else {
      OnMousePressDefault(x, y, button);
    }
    --mDispatchDepth; // Leave dispatch scope before flushing deferred deletes.
    if(mDispatchDepth == 0) { // Flush only at outermost dispatch frame.
      FlushDeferredDeletes();
    }
  }

  void AWindow::OnMouseReleaseModal(UNUSED int32_t x, UNUSED int32_t y, UNUSED uint32_t button) {
    if(mModalStack.empty()) // Guard against empty modal stack during release.
      return;
    ++mDispatchDepth; // Increment dispatch depth so callbacks can destroy modal safely.
    AWidget* target = nullptr;
    AWidget* top = mModalStack.back();
    if(mCapturedWidgetLeft) {
      if(top && mCapturedWidgetLeft->IsDescendantOf(top)) { // Keep capture if still in active modal.
        target = mCapturedWidgetLeft;
      }
      mCapturedWidgetLeft->MarkDirty(); // Mark captured widget dirty before clearing capture.
      mCapturedWidgetLeft = nullptr; // Clear capture before dispatching release.
    }
    if(!target) { // Fallback to top modal when no valid child capture exists.
      target = top;
    }
    if(target && target->Visible() && target->Enabled()) {
      auto [localX, localY] = target->ToLocalCoords(x, y); // Convert window coords to target local space.
      switch(button) {
        case BTN_LEFT:
          target->OnMouseUpLeft(localX, localY); // Fires release and click callbacks on buttons.
          break;
        case BTN_RIGHT:
          target->OnMouseUpRight(localX, localY);
          break;
        case BTN_MIDDLE:
          target->OnMouseUpMiddle(localX, localY);
          break;
        default:
          target->OnMouseUpOther(localX, localY, button);
          break;
      }
    }
    --mDispatchDepth; // Decrement dispatch depth after modal release.
    if(mDispatchDepth == 0) { // Flush widgets removed inside click/close callbacks.
      FlushDeferredDeletes();
    }
    RequestRedraw(); // Schedule repaint after release handling.
  }

  void AWindow::OnMouseReleaseDefault(UNUSED int32_t x, UNUSED int32_t y, UNUSED uint32_t button) {
    if(!mModalStack.empty()) {
      D1("modal {}", mModalStack.size())
      OnMouseReleaseModal(x, y, button);
      return;
    }
    AWidget* consumed = nullptr;
    switch(button) {
      case BTN_LEFT: {
        D2("BTN_LEFT release");
// 1. CAPTURED ROUTING
        if(mCapturedWidgetLeft != nullptr) {
          AWidget* target = mCapturedWidgetLeft;
          mCapturedWidgetLeft = nullptr;// Clear capture early to prevent re-entrancy
          target->MarkDirty();
          target->Pressed(false);
// Convert window coordinates directly to target's local coordinate space
// handling parent hierarchies and rotation identical to OnMousePress
          int32_t relX = x - target->X();
          int32_t relY = y - target->Y();
          if(target->Parent() != nullptr) {
            auto [pX, pY] = target->Parent()->ToLocalCoords(x, y);
            relX = pX - target->X();
            relY = pY - target->Y();
          }
          auto [localX, localY] = CalculateCoordsRotatedFull(relX, relY, target->SizeX(), target->SizeY(),
              target->Angle());
          D2("Dispatching captured release to '[{}]' with local coords ({}, {})", target->Text(), localX, localY);
          consumed = target->OnMouseUpLeft(localX, localY);
          if(consumed != nullptr) {
            D2("Release consumed by captured widget '[{}]'", consumed->Text());
          }
        }
// 2. FALLBACK ROUTING (No Captured Widget)
        else {
          D2("widget was not captured")
          for(auto it = mWidg.rbegin(); it != mWidg.rend(); ++it) {
            AWidget* widget = it->get();
            if(!widget->Visible() || !widget->Enabled())
              continue;
            int32_t relX = x - widget->X();
            int32_t relY = y - widget->Y();
            auto [localX, localY] = CalculateCoordsRotatedFull(relX, relY, widget->SizeX(), widget->SizeY(),
                widget->Angle());
// Check clipping on root container before recursing
            if(widget->ClipChildren()) {
              bool inBounds = (localX >= 0 && localX < SafeINT32(widget->SizeX()) && localY >= 0
                  && localY < SafeINT32(widget->SizeY()));
              if(!inBounds) {
                continue;// Skip root widget if mouse release is outside clipped container
              }
            }
            consumed = widget->OnMouseUpLeft(localX, localY);
            if(consumed != nullptr) {
              D2("Release consumed by '[{}]'", consumed->Text());
              break;
            }
          }
        }
        if(consumed == nullptr) {
          D2("Release not consumed");
        }
        break;
      }
      default:
        D2("Unhandled button release")
        break;
    }
    D2()
    RequestRedraw();
  }

  void AWindow::OnMouseRelease(UNUSED int32_t x, UNUSED int32_t y, UNUSED uint32_t button) {
    D1("x {} y {} button {}", x, y, button);
    ++mDispatchDepth; // Enter dispatch scope: protect caller/child loops from UAF.
    if(mMouseReleaseCallback) {
      mMouseReleaseCallback(this, mMouseReleaseCallbackData, x, y, button);
    }
    else {
      OnMouseReleaseDefault(x, y, button);
    }
    --mDispatchDepth; // Restore nesting depth before checking flush condition.
    if(mDispatchDepth == 0) { // Safe to destroy widgets removed inside click callbacks.
      FlushDeferredDeletes();
    }
  }

  void AWindow::OnMouseMove(int32_t x, int32_t y) {
    D3("mouse move global coords {} {}", x, y);
    if(!mModalStack.empty()) {
      if(mCapturedWidgetLeft) {
        if(mCapturedWidgetLeft->IsDescendantOf(mModalStack.back())) {
          auto [localX, localY] = mCapturedWidgetLeft->ToLocalCoords(x, y);
          mCapturedWidgetLeft->OnMouseMove(localX, localY);
        }
        else {
          mCapturedWidgetLeft = nullptr;
        }
        return;
      }
      AWidget* top = mModalStack.back();
      auto [localX, localY] = top->ToLocalCoords(x, y);
      AWidget* hit = top->HitTestLocal(localX, localY);
      if(hit) {
        auto [hitLocalX, hitLocalY] = hit->ToLocalCoords(x, y);
        hit->OnMouseMove(hitLocalX, hitLocalY);
        if(mHLWidget != hit) {
          if(mHLWidget) {
            mHLWidget->HL(false);
            mHLWidget = nullptr;
          }
          if(hit->mHLEnabled) {
            mHLWidget = hit;
            hit->HL(true);
          }
        }
      }
      else {
        if(mHLWidget) {
          mHLWidget->HL(false);
          mHLWidget = nullptr;
        }
      }
      return;
    }
// ---- 2. Normal Window Left-Button Capture ----
    if(mCapturedWidgetLeft) {
      auto [localX, localY] = mCapturedWidgetLeft->ToLocalCoords(x, y);
      mCapturedWidgetLeft->OnMouseMove(localX, localY);
      return;// don't also send to hovered widget
    }
// ---- 3. Normal Hit-Test Path (No Capture) ----
    AWidget* hit = FindWidgetAt(x, y);
    if(hit) {
      auto [hitLocalX, hitLocalY] = hit->ToLocalCoords(x, y);
      hit->OnMouseMove(hitLocalX, hitLocalY);

      if(mHLWidget != hit) {
        if(mHLWidget) {
          mHLWidget->HL(false);
          mHLWidget = nullptr;
        }
        if(hit->mHLEnabled) {
          mHLWidget = hit;
          hit->HL(true);
        }
      }
    }
    else {
      if(mHLWidget) {
        mHLWidget->HL(false);
        mHLWidget = nullptr;
      }
    }
  }

  void AWindow::OnMouseEnter(UNUSED int32_t x, UNUSED int32_t y) {
    D2("mouse enter {} {}", x, y)
    BackendCursor(AUICursorType::Default);
  }

  void AWindow::OnMouseLeave(UNUSED int32_t x, UNUSED int32_t y) {
    D2("mouse leave {} {}", x, y)
    if(mHLWidget) {
      mHLWidget->HL(false);
      mHLWidget = nullptr;
    }
  }

  void AWindow::RequestRedraw() {
    D4("Window redraw request: {} done: {} wakeups {}", mRedrawCounter, mRedrawCounterDone, mAUI->WakeupCounter())
    mNeedsRepaint = true;
    mRedrawCounter++;
    mAUI->RequestRedraw();
  }

  void AWindow::OnMouseWheel(int32_t x, int32_t y, int32_t delta) {
    D2("mouse wheel {} {} delta {}", x, y, delta)
    if(!mModalStack.empty()) {
      AWidget* top = mModalStack.back();
      auto [localX, localY] = top->ToLocalCoords(x, y);
      top->DispatchMouseWheel(localX, localY, delta);
      return;
    }
// Otherwise, forward to children using the last known mouse position
    for(auto it = mWidg.rbegin(); it != mWidg.rend(); ++it) {
      AWidget* widget = it->get();
      if(!widget->Visible())
        continue;
      if(widget->DispatchMouseWheel(x, y, delta))
        return;// stop at first consumer
    }
  }

  AWidget* AWindow::FindWidgetAt(int32_t x, int32_t y) {
// Iterate front-to-back (topmost rendered widgets first)
    for(auto it = mWidg.rbegin(); it != mWidg.rend(); ++it) {
      AWidget* widget = it->get();
// Ignore hidden or disabled branches
      if(!widget->Visible() || !widget->Enabled()) {
        continue;
      }
// Convert Window Coords -> Root Widget Local Coords
      int32_t localX = x - widget->X();
      int32_t localY = y - widget->Y();
// Ask the root widget to search itself and its subtree using local space
      AWidget* found = widget->HitTestLocal(localX, localY);
      if(found != nullptr) {
        return found;// Found the deepest targeted widget under the cursor
      }
    }
    return nullptr;// Hovering over empty window space
  }

  void AWindow::BGColor(uint32_t v) {
    mBGColor = v;
    RequestRedraw();
  }

  void AWindow::SetMousePressCallback(WndMouseButtonCallback3 callback, void* anyData = nullptr) {
    mMousePressCallback = std::move(callback);
    mMousePressCallbackData = anyData;
    D1("userData={}", (uint64_t)anyData)
  }

  void AWindow::SetMouseReleaseCallback(WndMouseButtonCallback3 callback, void* anyData = nullptr) {
    mMouseReleaseCallback = std::move(callback);
    mMouseReleaseCallbackData = anyData;
    D1("userData={}", (uint64_t)anyData)
  }

  void AWindow::MouseClick(int32_t x, int32_t y) {
    ++mDispatchDepth; // Keep widgets alive across combined press+release simulation.
    OnMousePress(x, y, BTN_LEFT);
    OnMouseRelease(x, y, BTN_LEFT);
    --mDispatchDepth; // Decrement after both halves complete.
    if(mDispatchDepth == 0) { // Flush deferred deletions once per synthetic click.
      FlushDeferredDeletes();
    }
  }

  void AWindow::LayoutUpdate() {
    D2()
    for(auto it = mWidg.rbegin(); it != mWidg.rend(); ++it) {
      AWidget* widget = it->get();
      widget->LayoutDirty();
      widget->LayoutUpdate();
    }
  }

  void AWindow::OnKeyEvent(const AUIKeyEvent& event) {
    if(!mModalStack.empty()) {
      AWidget* top = mModalStack.back();
// If focused widget exists and is inside the modal, use it
      if(mFocusedWidget && mFocusedWidget->IsDescendantOf(top)) {
        mFocusedWidget->OnKeyEvent(event);
      }
      else {
// Move focus to the modal (or its first focusable child)
        if(top->Focusable()) {
          FocusedWidget(top);
        }
        else {
          AWidget* focusable = top->FindFirstFocusable();
          if(focusable)
            FocusedWidget(focusable);
          else
            FocusedWidget(top);
        }
        if(mFocusedWidget) {
          mFocusedWidget->OnKeyEvent(event);
        }
      }
      return;
    }
    if(mFocusedWidget && mFocusedWidget->Enabled()) {
      mFocusedWidget->OnKeyEvent(event);
    }
  }

  void AWindow::FocusedWidget(AWidget* v) {
    if(mFocusedWidget == v)
      return;
    AWidget* oldFocused = mFocusedWidget;
    mFocusedWidget = v;
    if(oldFocused) {
      oldFocused->OnFocusLost();
    }
// Ensure mFocusedWidget wasn't reassigned inside OnFocusLost()
    if(mFocusedWidget == v && mFocusedWidget) {
      mFocusedWidget->OnFocusGained();
    }
    RequestRedraw();
  }

  void AWindow::BringToFront(AWidget* child) {
    D1("widget {}", child->Text())
    auto it = std::find_if(mWidg.begin(), mWidg.end(), [child](const std::unique_ptr<AWidget>& ptr) {
      return ptr.get() == child;
    });
    if(it != mWidg.end() && it != mWidg.end() - 1) {
      std::unique_ptr<AWidget> ptr = std::move(*it);
      mWidg.erase(it);
      mWidg.push_back(std::move(ptr));
    }
  }

  void AWindow::MouseDown(int32_t x, int32_t y) {
    OnMousePress(x, y, BTN_LEFT);
  }

  void AWindow::MouseUp(int32_t x, int32_t y) {
    OnMouseRelease(x, y, BTN_LEFT);
  }

  bool AWindow::ProcessDropdown(int32_t x, int32_t y) {
    if(!mActiveDropDown)
      return false;
    AWidget* list = mActiveDropDown->DropList();
    if(list) {
      int32_t lx = list->AbsX();
      int32_t ly = list->AbsY();
      int32_t lr = lx + static_cast<int32_t>(list->SizeX());
      int32_t lb = ly + static_cast<int32_t>(list->SizeY());
// If outside, close and return true
      if(x < lx || x >= lr || y < ly || y >= lb) {
        mActiveDropDown->CloseDropDown();
        return true;
      }
    }
    return false;// click inside list, keep dropdown open
  }

  void AWindow::RemoveWidget(AWidget* v) {
    if(!v)
      return;
    std::unique_ptr<AWidget> deadWidget;
    const auto erasedCount = std::erase_if(mWidg, [v, &deadWidget](auto& up) noexcept {
      if(up.get() == v) {
        deadWidget = std::move(up);
        return true;
      }
      return false;
    });
    if(erasedCount == 0) {
      D1("widget not deleted");
      return;
    }
    DetachWidgetReferences(v);
    if(mDispatchDepth > 0) {
      // Defer destruction until active event dispatch unwinds.
      mDeferredDeletes.push_back(std::move(deadWidget));
    }
    else {
      deadWidget.reset();
    }
    D1("widget deleted");
    RequestRedraw();
  }

  void AWindow::CapturedWidgetLeft(AWidget* v) {
    mCapturedWidgetLeft = v;
  }

  void AWindow::Show() {
    if(mHidden) {
      BackendShow();
      mHidden = false;
    }
  }

  void AWindow::Hide() {
    if(!mHidden) {
      BackendHide();
      mHidden = true;
    }
  }

  void AWindow::DetachWidgetReferences(AWidget* root) {
    if(!root)
      return;
    // Remove root and any descendants from the modal stack to avoid dangling pointers.
    std::erase_if(mModalStack, [root](AWidget* m) noexcept {
      return m == root || (m && m->IsDescendantOf(root));
    });
    if(mCapturedWidgetLeft && (mCapturedWidgetLeft == root || mCapturedWidgetLeft->IsDescendantOf(root))) {
      mCapturedWidgetLeft = nullptr;
    }
    if(mFocusedWidget && (mFocusedWidget == root || mFocusedWidget->IsDescendantOf(root))) {
      mFocusedWidget = nullptr;
    }
    if(mHLWidget && (mHLWidget == root || mHLWidget->IsDescendantOf(root))) {
      mHLWidget = nullptr;
    }
  }

  void AWindow::FlushDeferredDeletes() {
    // Swap out first so destructors running callbacks cannot re-enter the same vector.
    std::vector<std::unique_ptr<AWidget>> pending;
    pending.swap(mDeferredDeletes);
    pending.clear();
  }

  void AWindow::Clear() {
    mModalStack.clear();
    mCapturedWidgetLeft = nullptr;
    mFocusedWidget = nullptr;
    mHLWidget = nullptr;
    mWidg.clear();
    FlushDeferredDeletes();
  }

}
