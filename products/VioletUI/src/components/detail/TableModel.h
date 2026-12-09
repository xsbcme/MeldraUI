#pragma once
#include <span>
#include <vector>
#include <violet_ui/components/Table.h>

namespace violet_ui::detail
{
// Pure LU constraint allocation. Fixed columns never shrink; auto columns share remaining space.
std::vector<float> ResolveTableColumns(std::span<const TableColumnView> columns, float availableWidth);
void ValidateTableDimension(float value);
} // namespace violet_ui::detail
