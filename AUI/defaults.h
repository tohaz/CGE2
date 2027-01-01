#ifndef DEFAULTS_H_
#define DEFAULTS_H_

#define DEBUG_LEVEL 1

// try {deference 0}
// catch(SegmentationFault:) {}

#define UNUSED [[maybe_unused]]
//
inline void print_stack() {
  void* buffer[64];
  int32_t size = backtrace(buffer, 64);
  char** symbols = backtrace_symbols(buffer, size);
  if(!symbols)
    return;
  for(int i = 1; i < size; ++i) {
    std::string entry = symbols[i];
    size_t first = entry.find('(');
    size_t last = entry.find('+');
    if(first != std::string::npos && last != std::string::npos && first < last) {
      std::string mangled = entry.substr(first + 1, last - first - 1);
      int status = 0;
      char* demangled = abi::__cxa_demangle(mangled.c_str(), nullptr, nullptr, &status);
      if(status == 0 && demangled) {
        std::printf("  #%d %s\n", i, demangled);
        std::free(demangled);
        continue;
      }
    }
    std::printf(" #%d %s\n", i, symbols[i]);
  }
  std::free(symbols);
}

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
  #error "Not tested on Big-endian system"
#elif defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
//  #error "Little-endian"
#else
  #error "Unknown Endianness"
#endif

static_assert(sizeof(char) == 1, "char must be 1 bytes");
static_assert(sizeof(short) == 2, "short must be 2 bytes");
static_assert(sizeof(int) == 4, "integer must be 4 bytes");
static_assert(sizeof(long) == 8, "long must be 8 bytes");
//
#ifdef BUILDING_MY_STATIC_LIB
template <int N>
struct ProhibitedType {
    static_assert(N == 0,
    "\n==================================================\n"
    " AUI LIBRARY COMPILATION ERROR:\n"
    " Standard built-in integer types are prohibited!\n"
    " Please use fixed-width types:\n"
    " - Instead of 'int'      -> use 'int32_t'\n"
    " - Instead of 'short'    -> use 'int16_t'\n"
    " - Instead of 'unsigned' -> use 'uint32_t'\n"
    "==================================================");
    using type = void;
};


#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wkeyword-macro"
#elif defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wkeyword-macro"
#endif
#define int      typename ProhibitedType<1>::type
#define short    typename ProhibitedType<1>::type
#define long     typename ProhibitedType<1>::type
#define unsigned typename ProhibitedType<1>::type
#define signed   typename ProhibitedType<1>::type
//#define char     typename ProhibitedType<1>::type

#if defined(__clang__)
  #pragma clang diagnostic pop
#elif defined(__GNUC__)
  #pragma GCC diagnostic pop
#endif


#endif // BUILDING_MY_STATIC_LIB

#pragma pack(push, 1)

union ARGBColor {
    uint32_t value;
    struct {
        uint8_t b;// Least significant byte (LSB) on Little-Endian x86_64 storage layouts
        uint8_t g;
        uint8_t r;
        uint8_t a;// Most significant byte (MSB) on Little-Endian x86_64 storage layouts matching 0xAARRGGBB
    } argb;
    ARGBColor() :
        value(0xFF000000U) {}
    ARGBColor(uint32_t val) :
        value(val) {}
    ARGBColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255U) {
      argb.a = alpha;
      argb.r = red;
      argb.g = green;
      argb.b = blue;
    }
    uint8_t getLuminance() const {
      return static_cast<uint8_t>((static_cast<uint32_t>(argb.r) + static_cast<uint32_t>(argb.g)
          + static_cast<uint32_t>(argb.b)) / 3U);
    }
    operator uint32_t() const {return value;}
    void Clear() {value = 0U;}
};
#pragma pack(pop)

#define AUI_XCB_FD_INDEX 0
#define AUI_WAYLAND_FD_INDEX 1
#define AUI_SELFPIPE_FD_INDEX 2
#define AUI_FD_NUM 3
#define AUI_NUM_BUFFERS 3
#define AUI_HL_SHIFT 30
#define AUI_DARKEN_SHIFT 60
//// AWindow
#define AUI_DEFAULT_WINDOW_SZX 100
#define AUI_DEFAULT_WINDOW_SZY 100
// orange 0xFFFF8000 dark grey 0xFF2E3440
#define AUI_DEFAULT_WINDOW_BG 0xFFAAAAAAU
//// AButton
#define AUI_DEFAULT_BUTTON_X 10
#define AUI_DEFAULT_BUTTON_Y 10
#define AUI_DEFAULT_BUTTON_SZX 80
#define AUI_DEFAULT_BUTTON_SZY 30
#define AUI_DEFAULT_BUTTON_BORDERW 4
#define AUI_DEFAULT_BUTTON_BG 0xFFCCCCCC
//// AInputBox
#define AUI_DEFAULT_INPUT_X 15
#define AUI_DEFAULT_INPUT_Y 15
#define AUI_DEFAULT_INPUT_SZX 80
#define AUI_DEFAULT_INPUT_SZY 20
#define AUI_DEFAULT_INPUT_BG 0xFFAACCAA
#define AUI_DEFAULT_INPUT_FG 0xFF000000
#define AUI_DEFAULT_INPUT_BORDERW 2
//// ALabel
#define AUI_DEFAULT_LABEL_BG 0xFFAAAAFF
#define AUI_DEFAULT_LABEL_X 1
#define AUI_DEFAULT_LABEL_Y 1
#define AUI_DEFAULT_LABEL_SZX 120
#define AUI_DEFAULT_LABEL_SZY 30
#define AUI_DEFAULT_LABEL_BORDERW 0
#define AUI_DEFAULT_LABEL_TEXT "label me"
//// AList
// ABox
#define AUI_BOX_X 5
#define AUI_BOX_Y 5
#define AUI_BOX_SZX 100
#define AUI_BOX_SZY 100
#define AUI_BOX_BG 0xFF00FF00
//// ATable
#define AUI_TABLE_CELL_W 50


//1. Selection & Value Inputs (High Priority)
//CheckBox: Binary choice (checked / unchecked / indeterminate).
//RadioButton / RadioGroup: Single selection from a small mutually exclusive set.
//Switch / Toggle: Modern replacement for binary checkboxes (often used for settings).
//Slider: Numeric continuous or stepped range input (volume, opacity, zoom).
//SpinBox / NumberInput: Text input constrained to numbers with step up/down buttons.
//2. Navigation & Hierarchical Data
//TabControl / TabView: Switching between multiple panels within a single window.
//TreeView / Tree: Displaying hierarchical data (file trees, scene graphs, organization charts).
//Accordion / Collapsible: Vertical stack of expandable/collapsible headers.
//ToolBar: Horizontal/vertical strip holding quick-action buttons and dropdowns.
//Breadcrumb: Hierarchical navigation path (e.g., File Explorer path).
//3. Feedback, Popups & Overlays
//Tooltip: Brief floating explanation on hover.
//ContextMenu: Right-click popup menu attached to specific coordinates or widgets.
//Toast / Notification: Temporary auto-dismissing feedback banner (e.g., "Saved successfully").
//Popover / Dropdown: Floating container tied to an anchor (broader than a basic combo list).
//Spinner / ActivityIndicator: Indeterminate loading state indicator.
//Badge: Small notification counter or tag attached to another widget (e.g., unread messages).
//4. Layout & Content Containers
//Splitter / SplitPane: Resizable divider separating two panels (horizontal or vertical).
//ScrollArea / ScrollPane: Higher-level scrollable wrapper (combines Box + ScrollBar).
//Card: Elevated/bordered panel grouping related content together.
//Grid: Multi-column/row responsive layout primitive.
//5. Advanced & Complex Inputs
//DatePicker / TimePicker: Visual calendar/clock popups for temporal input.
//ColorPicker: Palette and slider tool for choosing RGB/HSL values.
//Image / PictureView: Native asset, vector, or bitmap display widget.
//RichText / CodeEditor: Multi-line styled text display or syntax-highlighted editor.

enum class AUIWidgetType {
  unset = 1,
  defaultBox = 1000,
  defaultWindow = 1001,
  defaultButton = 1002,
  defaultList = 1003,
  defaultLabel = 1004,
  defaultInputBox = 1005,
  defaultTable = 1006,
  defaultMenu = 1007,
  defaultModalWindow = 1008,
  defaultComboBox = 1009,
  defaultProgressBar = 1010,
  defaultScrollBar = 1011,
};

enum class AUIWindowType {
  unset = 2,
  Wayland = 2001,
  X11 = 2002
};

enum class AUIOrientation {
  unset = 0,
  vertical = 1,
  horizontal = 2
};

enum class AUIHAlign {
  center = 1,
  left = 2,
  right = 3
};

enum class AUIVAlign {
  center = 1, top = 2, bottom = 3
};

enum class AUIBorderStyle {
  Flat = 1, Simple3D = 2
};

enum class AUIBackgroundStyle {
  Flat = 1, Gradient = 2
};

enum class AUIDirection {
  unset = 1, left = 2, right = 3, top = 4, bottom = 5
};

enum class AUICursorType {
  Default, HResize, VResize
};

enum class AUIKeyCode : uint32_t {
  None = 0,
  Enter,
  Backspace,
  Delete,
  Insert,
  Left,
  Right,
  Up,
  Down,
  Home,
  End,
  Tab,
  Escape,
  Space
// Add others as needed
};

enum class AUIModifier : uint8_t {
  None = 0,
  Shift = 1 << 0,
  Ctrl = 1 << 1,
  Alt = 1 << 2,
  Super = 1 << 3,
};

inline AUIModifier operator|(AUIModifier a, AUIModifier b) {
  return static_cast<AUIModifier>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline AUIModifier operator&(AUIModifier a, AUIModifier b) {
  return static_cast<AUIModifier>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline AUIModifier& operator|=(AUIModifier& a, AUIModifier b) {
  a = a | b;
  return a;
}

struct AUIKeyEvent {
    bool pressed;// true = key down, false = key up
    uint32_t unicode;// Unicode code point (0 if not a printable character)
    AUIKeyCode code;// logical key code (for non‑printable keys)
    AUIModifier modifiers;// active modifiers
};


#ifndef AUI_GIT_VERSION
#define AUI_GIT_VERSION "Not a controlled build"
#endif

namespace detail {
// 1. Compile-time check to detect if the format string contains printf-style specifiers (%)
  constexpr bool IsPrintfStyle(std::string_view fmt) {
    for(size_t i = 0; i < fmt.size(); ++i) {
      if(fmt[i] == '%') {
        if(i + 1 < fmt.size() && fmt[i + 1] == '%') {
          i++;// Skip escaped '%%'
          continue;
        }
        return true;
      }
    }
    return false;
  }


// 2. Universal output engine (Protected by int32_t types against the aggressive '#define int' macro)
  template<typename ... Args>
  void SmartInternalPrint(std::string_view prefix, int32_t lvl, const char *file, const char *func, int32_t line,
      Args &&... args) {
    try {
      std::string header = std::format("{}{} {}|{}({}): ", prefix, lvl, file, func, line);

// Case A: No arguments provided at all (e.g., D() or E() empty calls)
      if constexpr (sizeof...(args) == 0) {
        std::print("{}\n", header);
      }
      else {
// Extract the first argument as the primary payload/format string
        auto payload = [](auto &&first, auto &&... rest) {
          return std::pair { std::forward<decltype(first)>(first), sizeof...(rest) };
        }(std::forward<Args>(args)...);
// Case B: Exactly one argument provided (treated as a raw unformatted text string)
        if constexpr (sizeof...(args) == 1) {
          std::print("{}{}\n", header, std::get < 0 > (payload));
        }
        else {
// Case C: Multiple arguments provided. Extract format string and forward parameters:
          auto [fmt_arg, rest_size] = payload;
          std::string_view fmt = fmt_arg;

          if(IsPrintfStyle(fmt)) {
            std::print("{}", header);
// Forward parameters into standard C printf via a helper lambda unpacking the variadic tail
            [&](auto&&, auto &&... actual_args) {
              std::printf(fmt.data(), std::forward<decltype(actual_args)>(actual_args)...);
            }(std::forward<Args>(args)...);
            std::print("\n");
          }
          else {
// Modern C++ curly-braces {} style
            [&](auto&&, auto &&... actual_args) {
              std::string message = std::vformat(fmt, std::make_format_args(actual_args...));
              std::print("{}{}\n", header, message);
            }(std::forward<Args>(args)...);
          }
        }
      }
    } catch (const std::exception &__debug_e) {
      std::print("!!! DEBUG FORMAT ERROR at {}|{}({}): ", file, func, line);
      std::println("{} !!!", __debug_e.what());
    }
  }

// 3. Dedicated timestamp printing engine for the DT macro
  template<typename ... Args>
  void SmartDateTimePrint(const char *file, const char *func, int32_t line, Args &&... args) {
    try {
      auto now = std::chrono::system_clock::now();
      auto ms = std::chrono::duration_cast < std::chrono::milliseconds > (now.time_since_epoch()) % 1000;
      std::string header = std::format("{:%H:%M:%S}.{:03d} {}|{}({}): ", now, static_cast<int32_t>(ms.count()), file,
          func, line);

      if constexpr (sizeof...(args) == 0) {
        std::print("{}Timestamp marker\n", header);
      }
      else {
        if constexpr (sizeof...(args) == 1) {
          auto [fmt_arg, _] = [](auto &&first, auto &&... rest) {
            return std::pair { first, 0 };
          }(std::forward<Args>(args)...);
          std::print("{}{}\n", header, fmt_arg);
        }
        else {
          auto [fmt_arg, _] = [](auto &&first, auto &&... rest) {
            return std::pair { first, sizeof...(rest) };
          }(std::forward<Args>(args)...);
          std::string_view fmt = fmt_arg;

          if(IsPrintfStyle(fmt)) {
            std::print("{}", header);
            [&](auto&&, auto &&... actual_args) {
              std::printf(fmt.data(), std::forward<decltype(actual_args)>(actual_args)...);
            }(std::forward<Args>(args)...);
            std::print("\n");
          }
          else {
            [&](auto&&, auto &&... actual_args) {
              std::string message = std::vformat(fmt, std::make_format_args(actual_args...));
              std::print("{}{}\n", header, message);
            }(std::forward<Args>(args)...);
          }
        }
      }
    } catch (const std::exception &__debug_e) {
      std::print("!!! DEBUG FORMAT ERROR at {}|{}({}): ", file, func, line);
      std::println("{} !!!", __debug_e.what());
    }
  }
}

//
#define INTERNAL_PRINT(prefix, lvl, ...) \
        ::detail::SmartInternalPrint(prefix, static_cast<int32_t>(lvl), __FILE__, __func__, static_cast<int32_t>(__LINE__) __VA_OPT__(,) __VA_ARGS__)
#define DT(...) \
    do { ::detail::SmartDateTimePrint(__FILE__, __func__, __LINE__ __VA_OPT__(,) __VA_ARGS__); } while (0);
#define D(...)       do { INTERNAL_PRINT("D", 1 __VA_OPT__(,) __VA_ARGS__); } while (0);
#define E(...)       do { INTERNAL_PRINT("E", 1 __VA_OPT__(,) __VA_ARGS__); print_stack(); exit(1); } while (0);

#define CONCAT_IMPL(x, y) x##y
#define CONCAT(x, y) CONCAT_IMPL(x, y)

#ifndef DEBUG_LEVEL
  #define DEBUG_LEVEL 0
#endif

#if DEBUG_LEVEL > 0
// Internal base printing macro (Seamlessly passes all variadic arguments via __VA_OPT__)
#define DD(...)      do { __VA_ARGS__; } while (0);
#define W()          do { try { std::println("W {}|{}({})", __FILE__, __func__, __LINE__); } catch(...) {} } while (0);
#define DS()         do { D("\n---Trace at {}:{}---", __FILE__, __LINE__); print_stack(); } while (0);
#define ST(fmt, ...) \
    ScopedTimer CONCAT(timer_, __LINE__)(std::format(fmt __VA_OPT__(,) __VA_ARGS__), std::source_location::current());

#else
    #define DD(...)      do {} while (0);
    #define W()          do {} while (0);
    #define DS()         do {} while (0);
#define ST(...)      do {} while (0);
#endif

// --- LEVEL 1 ---
#if DEBUG_LEVEL >= 1
#define D1(...) do { INTERNAL_PRINT("D", 1 __VA_OPT__(,) __VA_ARGS__); } while (0);
#define DS1() DS()
#define ST1(fmt, ...) \
    ScopedTimer CONCAT(timer_, __LINE__)(std::format(fmt __VA_OPT__(,) __VA_ARGS__), std::source_location::current());
#else
  #define D1(...) do {} while (0);
  #define DS1()   do {} while (0);
  #define ST1(...)      do {} while (0);
#endif

// --- LEVEL 2 ---
#if DEBUG_LEVEL >= 2
#define D2(...) do { INTERNAL_PRINT("D", 2 __VA_OPT__(,) __VA_ARGS__); } while (0);
#define DS2()   DS()
#define ST2(fmt, ...) \
    ScopedTimer CONCAT(timer_, __LINE__)(std::format(fmt __VA_OPT__(,) __VA_ARGS__), std::source_location::current());
#else
  #define D2(...) do {} while (0);
  #define DS2()   do {} while (0);
  #define ST2(...)      do {} while (0);
#endif

// --- LEVEL 3 ---
#if DEBUG_LEVEL >= 3
#define D3(...) do { INTERNAL_PRINT("D", 3 __VA_OPT__(,) __VA_ARGS__); } while (0);
#define DS3()   DS()
#define ST3(fmt, ...) \
    ScopedTimer CONCAT(timer_, __LINE__)(std::format(fmt __VA_OPT__(,) __VA_ARGS__), std::source_location::current());
#else
  #define D3(...) do {} while (0);
  #define DS3()   do {} while (0);
  #define ST3(...)      do {} while (0);
#endif

// --- LEVEL 4 ---
#if DEBUG_LEVEL >= 4
#define D4(...) do { INTERNAL_PRINT("D", 4 __VA_OPT__(,) __VA_ARGS__); } while (0);
#define ST4(fmt, ...) \
    ScopedTimer CONCAT(timer_, __LINE__)(std::format(fmt __VA_OPT__(,) __VA_ARGS__), std::source_location::current());
#else
  #define D4(...) do {} while (0);
  #define ST4(...)      do {} while (0);
#endif
//
//
//
template<typename T>
constexpr const void* ToPrintablePtr(const T &val) {
  if constexpr (std::is_null_pointer_v<std::remove_cvref_t<T>>) {
    return static_cast<const void*>(nullptr);
  }
  else if constexpr (std::is_pointer_v<std::remove_cvref_t<T>>) {
    return static_cast<const void*>(val);
  }
  else if constexpr (std::integral<std::remove_cvref_t<T>> || std::is_enum_v<std::remove_cvref_t<T>>) {
    return reinterpret_cast<const void*>(static_cast<uintptr_t>(val));
  }
  else {
    return static_cast<const void*>(&val);
  }
}

template<typename T, typename U>
constexpr bool safe_equal(T t, U u) {
  if constexpr (std::is_pointer_v<T> || std::is_null_pointer_v<T> ||
                std::is_pointer_v<U> || std::is_null_pointer_v<U>) {
    return t == u;
  } else {
    using Common = std::common_type_t<T, U>;
    return static_cast<Common>(t) == static_cast<Common>(u);
  }
}

//#define TEST_ASSERT(cond, errcode) do { if(!(cond)) { E("Test failed: {}", #cond); return errcode; } } while(0)
template<typename T>
struct ExpressionDecomposer {
    T lhs;
    template<typename U>
    bool operator==(const U &rhs) {
      if(lhs == rhs)
        return true;
      D(std::format("{} == {}", lhs, rhs))
      return false;
    }
    template<typename U>
    bool operator<(const U &rhs) {
      if(lhs < rhs)
        return true;
      D(std::format("{} < {}", lhs, rhs))
      return false;
    }
    template<typename U>
    bool operator>(const U &rhs) {
      if(lhs > rhs)
        return true;
      D(std::format("{} > {}", lhs, rhs))
      return false;
    }
    template<typename U>
    bool operator>=(const U &rhs) {
      if(lhs >= rhs)
        return true;
      D(std::format("{} >= {}", lhs, rhs))
      return false;
    }
    template<typename U>
    bool operator<=(const U &rhs) {
      if(lhs <= rhs)
        return true;
      D(std::format("{} <= {}", lhs, rhs))
      return false;
    }
};
struct DecomposeStart {
    template<typename T>
    ExpressionDecomposer<T> operator->*(T lhs) {
      return {lhs};
    }
};

#define TEST_ASSERT(cond, errcode) \
do { \
    if (!([&](){ return (DecomposeStart{} ->* cond); }())) { \
        E(std::format("Test failed: {}", #cond)); \
    } \
} while(0)

#define TEST_ASSERT_EQ(actual, expected, errcode) \
  do { \
    auto act = (actual); \
    auto exp = (expected); \
    if (!safe_equal(act, exp)) { \
      E("Test failed: {} == {} (actual: {}, expected: {})", \
        #actual, #expected, \
        ToPrintablePtr(act), \
        ToPrintablePtr(exp)); \
    } \
  } while(0)

#define TEST_ASSERT_NE(actual, expected, errcode) \
  do { \
    auto act = (actual); \
    auto exp = (expected); \
    if (safe_equal(act, exp)) { \
      E("Test failed: {} != {} (actual: {}, expected: {})", \
        #actual, #expected, \
        ToPrintablePtr(act), \
        ToPrintablePtr(exp)); \
    } \
  } while(0)
// ------------------------------------------------------------------
// Floating-point equality test with tolerance (returns on failure)
// ------------------------------------------------------------------
#define TEST_ASSERT_DOUBLE_EQ(actual, expected, errcode)                  \
  do {                                                                 \
    double a = (actual);                                             \
    double e = (expected);                                           \
    if (std::abs(a - e) > 1e-9) {                                    \
      E("Test failed: {} == {} (got {}, expected {})",             \
        #actual, #expected, a, e);                                 \
    }                                                                \
  } while(0)

inline std::string FormatWithSpaces(uint64_t value) {
  std::string s = std::to_string(value);
  int32_t n = (int32_t) s.length() - 3;
  while(n > 0) {
    s.insert((size_t) n, " ");
    n -= 3;
  }
  return s;
}

class ScopedTimer {
    std::string m_msg;
    std::chrono::time_point<std::chrono::high_resolution_clock> m_start;
    std::source_location m_loc;
  public:
// Only constructor: takes a pre‑formatted message and the caller’s location
    ScopedTimer(std::string msg, const std::source_location &loc) :
        m_msg(std::move(msg)), m_start(std::chrono::high_resolution_clock::now()), m_loc(loc) {
    }
    ~ScopedTimer() {
      auto end = std::chrono::high_resolution_clock::now();
      auto us = std::chrono::duration_cast < std::chrono::microseconds > (end - m_start).count();
      auto now = std::chrono::system_clock::now();
      auto ms = std::chrono::duration_cast < std::chrono::milliseconds > (now.time_since_epoch()) % 1000;
// Format the number manually to guarantee zero heap leakage
      std::string formatted_us = FormatWithSpaces((uint64_t) us);
// Print normally without using the :L locale flag
      std::println("{:%H:%M:%S}.{:03d} {}|{}({}): {}: {} µs", now, static_cast<int32_t>(ms.count()), m_loc.file_name(),
          m_loc.function_name(), m_loc.line(), m_msg, formatted_us);
    }
};

const std::unordered_map<std::string,int64_t> string_to_case{
  {"BackSpace", 1},
  {"space", 2},
  {"Return", 3},
  {"KP_Enter", 4},
  {"Left", 5},
  {"Right", 6},
  {"Delete", 7},
  {"Insert", 8}
};
//

static std::string BaseAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";


#endif // DEFAULTS_H_
