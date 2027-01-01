#include "AUILib.h"

namespace aui {
  AModalWindow::AModalWindow() {
    mDefaultFillBG = false;
    mDefaultDrawBorder = false;
    mSizeX = 400;
    mSizeY = 300;
    mBGColor = 0xFFF0F0F0;// content background
    mFontSize = 14;
    mVisible = false;
    mCloseOnOutsideClick = false;
    Title("some modal window");
  }

  AModalWindow::AModalWindow(std::string title) :
      AModalWindow() {
    mTitle = title;
  }

  void AModalWindow::Show() {
    D2()
    if(mVisible) // Re-sync modal state if mVisible was true without stack entry.
      return;
    AWidget::Show(); // Mark modal visible before pushing onto window modal stack.
    Modal(true); // Ensure modal is at the top of mModalStack for input routing.
    if(Wnd()) { // Request repaint after modal visibility and stack update.
      Wnd()->RequestRedraw(); // Schedule software composite pass.
    }
  }

  void AModalWindow::Hide() {
    if(!mVisible) // Avoid redundant hide when already hidden and unmodalized.
      return;
    mIsDragging = false; // Clear active title-bar drag on hide.
    Modal(false); // Remove this modal from mModalStack and restore focus.
    AWidget::Hide(); // Mark widget hidden after detaching modal state.
    if(Wnd()) // Guard window pointer before requesting redraw.
      Wnd()->RequestRedraw(); // Schedule repaint to clear modal pixels.
  }

  bool AModalWindow::IsInTitleBar(int32_t x, int32_t y) const {
    int32_t h = static_cast<int32_t>(mTitleBarHeight);
    return (y >= 0 && y < h && x >= 0 && x < static_cast<int32_t>(mSizeX));
  }

  bool AModalWindow::IsInCloseButton(int32_t x, int32_t y) const {
    const int32_t btnSize = 20;
    int32_t right = static_cast<int32_t>(mSizeX) - btnSize - 2;
    int32_t top = 4;
    return (x >= right && x < right + btnSize && y >= top && y < top + btnSize);
  }

  void AModalWindow::CloseModal() {
    CloseCallback cb = mCloseCallback;
    Hide();
    if(cb)
      cb(this);
  }

  void AModalWindow::OnDraw(uint32_t* buffer, uint32_t bufferW, uint32_t bufferH, int32_t offsetX, int32_t offsetY,
      int32_t clipL, int32_t clipT, int32_t clipR, int32_t clipB) const {
    int32_t w = static_cast<int32_t>(mSizeX);
    int32_t h = static_cast<int32_t>(mSizeY);
    int32_t absX = offsetX + X();
    int32_t absY = offsetY + Y();
    int32_t titleBarH = static_cast<int32_t>(mTitleBarHeight);
    int32_t visL = std::max(absX, clipL);
    int32_t visT = std::max(absY, clipT);
    int32_t visR = std::min(absX + w, clipR);
    int32_t visB = std::min(absY + h, clipB);
    if(visL >= visR || visT >= visB)
      return;
    auto fill = [&](int32_t x, int32_t y, int32_t rw, int32_t rh, uint32_t color) {
      int32_t fx = std::max(x, visL);
      int32_t fy = std::max(y, visT);
      int32_t fr = std::min(x + rw, visR);
      int32_t fb = std::min(y + rh, visB);
      if(fx < fr && fy < fb) {
        uint32_t fw = static_cast<uint32_t>(fr - fx);
        uint32_t fh = static_cast<uint32_t>(fb - fy);
        FillRect(buffer, bufferW, fx, fy, SafeINT32(fw), SafeINT32(fh), color);
      }
    };
// 1. Content background
    fill(absX, absY + titleBarH, w, h - titleBarH, mBGColor);
// 2. Title bar background
    fill(absX, absY, w, titleBarH, mTitleBarColor);
// 3. Border (flat, 2px)
    const uint32_t borderColor = 0xFF000000;
    fill(absX, absY, w, 2, borderColor);
    fill(absX, absY + h - 2, w, 2, borderColor);
    fill(absX, absY, 2, h, borderColor);
    fill(absX + w - 2, absY, 2, h, borderColor);
// 4. Title text
    if(!mTitle.empty()) {
      AUI* au = Wnd() ? Wnd()->EnginePtr() : nullptr;
      FT_Face face = au ? au->DefaultFontFace() : nullptr;
      if(face) {
        FT_Set_Pixel_Sizes(face, 0, mFontSize);
        int32_t tx = absX + 8;
        int32_t ty = absY + (titleBarH - static_cast<int32_t>(mFontSize)) / 2;
        ARect textBounds { tx, ty, static_cast<uint32_t>(w - 40), mFontSize };
        ARect clipBounds { visL, visT, static_cast<uint32_t>(visR - visL), static_cast<uint32_t>(visB - visT) };
        ATextStyle style { mTitleTextColor, mFontSize, AUIHAlign::left, AUIVAlign::center, 0.0 };
        DrawTextEx(buffer, bufferW, bufferH, textBounds, mTitle, face, style, &clipBounds);
      }
    }
// 5. Close button
    const int32_t btnSize = 20;
    int32_t btnX = absX + w - btnSize - 2;
    int32_t btnY = absY + 4;
    fill(btnX, btnY, btnSize, btnSize, mCloseButtonColor);
    AUI* au = Wnd() ? Wnd()->EnginePtr() : nullptr;
    FT_Face face = au ? au->DefaultFontFace() : nullptr;
    if(face) {
      FT_Set_Pixel_Sizes(face, 0, 12);
      ARect xBounds { btnX, btnY, btnSize, btnSize };
      ARect clipBounds { visL, visT, static_cast<uint32_t>(visR - visL), static_cast<uint32_t>(visB - visT) };
      ATextStyle style { 0xFFFFFFFF, 12, AUIHAlign::center, AUIVAlign::center, 0.0 };
      DrawTextEx(buffer, bufferW, bufferH, xBounds, "X", face, style, &clipBounds);
    }
  }

  AWidget* AModalWindow::OnMouseDownLeft(int32_t localX, int32_t localY) {
// Outside modal?
    if(localX < 0 || localX >= static_cast<int32_t>(mSizeX) || localY < 0 || localY >= static_cast<int32_t>(mSizeY)) {
      if(mCloseOnOutsideClick) {
        CloseModal();
        return this;
      }
      return nullptr;
    }
    if(IsInCloseButton(localX, localY)) {
      CloseModal();
      return this;
    }
    if(mDraggable && IsInTitleBar(localX, localY)) {
      mIsDragging = true;
      mDragStartWindowMouseX = AbsX() + localX;
      mDragStartWindowMouseY = AbsY() + localY;
      mDragStartWidgetX = X();
      mDragStartWidgetY = Y();
      return this;
    }
    return AWidget::OnMouseDownLeft(localX, localY);
  }

  bool AModalWindow::OnMouseMove(int32_t localX, int32_t localY) {
    if(mIsDragging) {
      int32_t windowMouseX = AbsX() + localX;
      int32_t windowMouseY = AbsY() + localY;
      int32_t newX = mDragStartWidgetX + (windowMouseX - mDragStartWindowMouseX);
      int32_t newY = mDragStartWidgetY + (windowMouseY - mDragStartWindowMouseY);
      Move(newX, newY);
      return true;
    }
    return AWidget::OnMouseMove(localX, localY);
  }

  AWidget* AModalWindow::OnMouseUpLeft(int32_t localX, int32_t localY) {
    if(mIsDragging) {
      mIsDragging = false;
      return this;
    }
    return AWidget::OnMouseUpLeft(localX, localY);
  }

  void AModalWindow::Init() {
    BGColor(DarkenColor(Wnd()->BGColor(), 3));
    AWidget::Init();
  }

}// namespace aui
