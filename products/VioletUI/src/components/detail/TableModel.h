#pragma once
#include <span>
#include <vector>
#include <violet_ui/components/Table.h>

namespace violet_ui::detail
{
// Pure LU constraint allocation. Fixed columns never shrink; auto columns share remaining space.
std::vector<float> ResolveTableColumns(std::span<const TableColumnView> columns, float availableWidth);
void ValidateTableDimension(float value);
// Current page only: retain off-page keys, original order and disabled rows.
void SetTableSelection(TableSelection &selection, std::span<const std::string> keys,
                       const std::vector<bool> &selectable, bool selected);
} // namespace violet_ui::detail
