#pragma once
namespace violet_ui
{
// Caller-owned validation result; controls never execute business validation.
enum class FieldStatus
{
    Default,
    Success,
    Warning,
    Error
};
} // namespace violet_ui
