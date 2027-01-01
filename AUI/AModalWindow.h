#pragma once

namespace aui {

class AModalWindow;

using CloseCallback = std::function<void(AModalWindow*)>;

class AModalWindow : public AWidgetFactory<AModalWindow> {
    friend class AWidgetFactory<AModalWindow>;
private:
    AModalWindow();
    AModalWindow(std::string title);
    [[nodiscard]] bool IsInTitleBar(int32_t x, int32_t y) const;
    [[nodiscard]] bool IsInCloseButton(int32_t x, int32_t y) const;
    void RequestRepaint();
    // Data Members
    std::string mTitle;
    uint32_t mTitleBarHeight = 28;
    uint32_t mTitleBarColor = 0xFF3B5998;
    uint32_t mTitleTextColor = 0xFFFFFFFF;
    uint32_t mCloseButtonColor = 0xFFFF5555;
    bool mCloseOnOutsideClick = false;
    bool mDraggable = true;
    bool mIsDragging = false;
    int32_t mDragStartWindowMouseX = 0;
    int32_t mDragStartWindowMouseY = 0;
    int32_t mDragStartWidgetX = 0;
    int32_t mDragStartWidgetY = 0;
    CloseCallback mCloseCallback;
    virtual void Init() override;
protected:
    void OnDraw(uint32_t* buffer, uint32_t bufferW, uint32_t bufferH,
                int32_t offsetX, int32_t offsetY,
                int32_t clipL, int32_t clipT, int32_t clipR, int32_t clipB) const override;
    AWidget* OnMouseDownLeft(int32_t localX, int32_t localY) override;
    bool OnMouseMove(int32_t localX, int32_t localY) override;
    AWidget* OnMouseUpLeft(int32_t localX, int32_t localY) override;
public:
    virtual ~AModalWindow() = default;
    // Window Management
    void Show();
    void Hide();
    // Configuration Setters
    void CloseOnOutsideClick(bool close) { mCloseOnOutsideClick = close; }
    void Draggable(bool draggable) { mDraggable = draggable; }
    void SetCloseCallback(CloseCallback cb) { mCloseCallback = std::move(cb); }
    void TitleBarHeight(uint32_t height);
    void TitleBarColor(uint32_t color);
    void TitleTextColor(uint32_t color);
    void CloseButtonColor(uint32_t color);
    void CloseModal();
};

} // namespace aui
