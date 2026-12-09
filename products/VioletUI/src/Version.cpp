#include "Version.generated.h"
#include <violet_ui/Version.h>
namespace violet_ui
{
BuildInfo GetBuildInfo() noexcept
{
    return {MELDRA_UI_PRODUCT_VERSION, MELDRA_UI_PRODUCT_REVISION, MELDRA_UI_PRODUCT_LABEL};
}
} // namespace violet_ui
