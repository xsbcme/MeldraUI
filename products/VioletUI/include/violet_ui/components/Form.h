#pragma once
#include <functional>
#include <violet_ui/Context.h>
namespace violet_ui
{
enum class LabelPosition
{
    Auto,
    Left,
    Top
};
struct FormOptions
{
    bool disabled = false;
    LabelPosition labelPosition = LabelPosition::Auto;
    float labelWidth = 0; // Logical units; 0 uses the product's responsive allocation.
    float itemGap = -1;   // LU; -1 inherits Theme, 0 removes the gap.
};
// Borrowed synchronous scope passed to Form's content slot. Never retain it past the callback.
class FormContext
{
  public:
    Context &Ui() const
    {
        return ui_;
    }
    const FormOptions &Options() const
    {
        return options_;
    }
    FormContext(const FormContext &) = delete;
    FormContext &operator=(const FormContext &) = delete;

  private:
    FormContext(Context &ui, const FormOptions &options) : ui_(ui), options_(options)
    {
    }
    Context &ui_;
    const FormOptions &options_;
    friend void Form(Context &, const char *, const FormOptions &,
                     const std::function<void(FormContext &)> &);
};
// Inside DrawMenu/StyleScope. Supplies defaults and disabled state; no implicit data/model registry.
// Entire content runs once. Data and cross-field logic remain explicit caller-owned C++ values.
void Form(Context &ui, const char *id, const FormOptions &options,
          const std::function<void(FormContext &)> &content);
} // namespace violet_ui
