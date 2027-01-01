// Omarchy's screensaver is a layer-shell overlay anchored to every edge with
// size 0 and exclusive zone -1. That asks Hyprland for the whole output, and
// a layer rule cannot set a margin. Exclusive zone -1 also ignores the
// monitor's reserved box. With a desired height of 0, arrangeLayerArray
// still subtracts margin.bottom from that full height, so the configure
// the client renders into is the visible half.

#include <hyprland/src/desktop/view/LayerSurface.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/protocols/LayerShell.hpp>

namespace Render {
    class IHyprRenderer;
}

#include <dlfcn.h>

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

static constexpr const char* ARRANGE_SYMBOL =
    "_ZN6Render13IHyprRenderer17arrangeLayerArrayEN9Hyprutils6Memory14CSharedPointerIN7Monitor8CMonitorEEERKSt6vectorINS2_12CWeakPointerIN7Desktop4View13CLayerSurfaceEEESaISC_EEbPNS1_4Math4CBoxE";

static constexpr const char* SAVER_NS = "org.omarchy.screensaver";

using ArrangeFn = void (*)(Render::IHyprRenderer*, PHLMONITOR, const std::vector<PHLLSREF>&, bool, Hyprutils::Math::CBox*);

static HANDLE        g_handle = nullptr;
static CFunctionHook* g_hook   = nullptr;
static SP<IPC::Socket1::SCommand> g_cmd;
static std::string   g_status = "waiting for a layer arrange\n";

struct FoldState {
    bool   clamshell = false;
    double ratio     = 0.5;
    double overlap   = 0;
    bool   ok        = false;
};

static bool json_bool(const std::string& body, const char* key, bool& out) {
    const std::string token = std::string("\"") + key + "\"";
    const auto        at    = body.find(token);
    if (at == std::string::npos)
        return false;
    auto colon = body.find(':', at + token.size());
    if (colon == std::string::npos)
        return false;
    auto pos = colon + 1;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
        ++pos;
    if (body.compare(pos, 4, "true") == 0) {
        out = true;
        return true;
    }
    if (body.compare(pos, 5, "false") == 0) {
        out = false;
        return true;
    }
    return false;
}

static bool json_number(const std::string& body, const char* key, double& out) {
    const std::string token = std::string("\"") + key + "\"";
    const auto        at    = body.find(token);
    if (at == std::string::npos)
        return false;
    auto colon = body.find(':', at + token.size());
    if (colon == std::string::npos)
        return false;
    auto pos = colon + 1;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
        ++pos;
    try {
        size_t used = 0;
        out         = std::stod(body.substr(pos), &used);
        return used > 0;
    } catch (const std::exception&) {
        return false;
    }
}

static FoldState read_fold() {
    static FoldState cached;
    static timespec  seen = {};

    const char* home = std::getenv("HOME");
    if (!home || !*home)
        return cached;

    const std::string path = std::string(home) + "/.local/state/omarchy/x1fold/state.json";
    struct stat       st;
    if (stat(path.c_str(), &st) != 0)
        return {};
    if (cached.ok && st.st_mtim.tv_sec == seen.tv_sec && st.st_mtim.tv_nsec == seen.tv_nsec)
        return cached;

    std::ifstream in(path);
    std::stringstream buf;
    buf << in.rdbuf();
    const std::string body = buf.str();

    FoldState next;
    next.ok = json_bool(body, "clamshell", next.clamshell);
    json_number(body, "cover_ratio", next.ratio);
    json_number(body, "overlap_px", next.overlap);
    if (!(next.ratio > 0.0))
        next.ratio = 0.5;
    cached = next;
    seen   = st.st_mtim;
    return cached;
}

static bool internal_panel(const std::string& name) {
    return name.rfind("eDP", 0) == 0 || name.rfind("LVDS", 0) == 0 || name.rfind("DSI", 0) == 0;
}

// Logical pixels above the folio. Zero on an external output, in landscape,
// and while clamshell is off. Same half as the reserved box: round(height *
// cover) plus the overlap slider.
static int cover_inset(const PHLMONITOR& monitor) {
    if (!monitor || !internal_panel(monitor->m_name))
        return 0;
    if (monitor->m_size.y < monitor->m_size.x)
        return 0;
    const FoldState fold = read_fold();
    if (!fold.clamshell)
        return 0;
    const double inset = std::round(monitor->m_size.y * fold.ratio) + fold.overlap;
    if (inset <= 0.0)
        return 0;
    const double limit = monitor->m_size.y - 1.0;
    return static_cast<int>(inset > limit ? limit : inset);
}

static void inset_screensaver(const PHLMONITOR& monitor, const std::vector<PHLLSREF>& layers) {
    const int inset = cover_inset(monitor);
    bool      saw   = false;
    for (const auto& layer : layers) {
        if (!layer || layer->m_namespace != SAVER_NS)
            continue;
        auto* resource = layer->m_layerSurface.get();
        if (!resource)
            continue;
        // Keep pending in step with current. The next client commit copies
        // pending over current before the following arrange.
        resource->m_pending.margin.bottom = inset;
        resource->m_current.margin.bottom = inset;
        saw                                = true;
    }
    if (!saw || !monitor)
        return;
    g_status = std::string(monitor->m_name) + " size " + std::to_string(static_cast<int>(monitor->m_size.x)) + "x" +
        std::to_string(static_cast<int>(monitor->m_size.y)) + " screensaver margin.bottom " + std::to_string(inset) + "\n";
}

static void arrange_hook(Render::IHyprRenderer* self, PHLMONITOR monitor, const std::vector<PHLLSREF>& layers, bool exclusive, Hyprutils::Math::CBox* usable) {
    inset_screensaver(monitor, layers);
    if (g_hook && g_hook->m_original)
        reinterpret_cast<ArrangeFn>(g_hook->m_original)(self, monitor, layers, exclusive, usable);
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    g_handle = handle;

    const auto version = HyprlandAPI::getHyprlandVersion(handle);
    if (version.hash != GIT_COMMIT_HASH)
        return {"x1fold-screensaver", "disabled, Hyprland changed; run setup.sh to rebuild", "dubhagen", "1"};

    void* symbol = dlsym(RTLD_DEFAULT, ARRANGE_SYMBOL);
    if (!symbol)
        return {"x1fold-screensaver", "disabled, arrangeLayerArray is not exported", "dubhagen", "1"};

    g_hook = HyprlandAPI::createFunctionHook(handle, symbol, reinterpret_cast<void*>(arrange_hook));
    if (!g_hook || !g_hook->hook())
        return {"x1fold-screensaver", "disabled, could not hook layer arrange", "dubhagen", "1"};

    IPC::Socket1::SCommand cmd;
    cmd.name    = "x1foldss";
    cmd.handler = [](const IPC::Socket1::SRequest&) { return IPC::Socket1::SResponse{g_status}; };
    g_cmd       = HyprlandAPI::registerHyprCtlCommand(handle, cmd);

    return {"x1fold-screensaver", "Keep the screensaver overlay in the clamshell viewport", "dubhagen", "1"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    if (g_handle && g_hook)
        HyprlandAPI::removeFunctionHook(g_handle, g_hook);
    g_hook   = nullptr;
    g_handle = nullptr;
    g_cmd.reset();
}
