#include "SlingReticle.h"
#include "SlingPlacement.h"

#include <windows.h>
#include <intrin.h>
#include <MinHook.h>
#include <atomic>
#include <cstring>

namespace SlingReticle {
namespace {
using namespace Tracking65;
using Draw = void(*)(void*, void*, void*);

constexpr uintptr_t guiGlobal = 0x279c6b0;
constexpr uintptr_t rendererGlobal = 0x23a35d0;
constexpr uintptr_t drawAnimatedBitmap = 0x13ae540;
constexpr uintptr_t submitBitmap = 0x1434870;
constexpr uintptr_t afterSlingBitmapSubmit = 0x13aeb07;

uintptr_t game{};
Draw originalBitmap{}, originalSubmit{};
LogFn print{};
std::atomic<bool> active{};
std::atomic<bool> reported{};
thread_local bool slingBitmap{};

struct Corners { float xy[8]; };

template<class T> T read(const void* object, size_t offset = 0) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(object) + offset);
}

bool hasType(const void* object, uintptr_t vtable) {
    return object && read<uintptr_t>(object) == game + vtable;
}

void* resolve(const void* object, size_t offset) {
    const auto handle = read<void*>(object, offset);
    return handle && read<unsigned>(handle, 0x18) == read<unsigned>(object, offset + 8)
        ? read<void*>(handle) : nullptr;
}

void* reticleDialog() {
    const auto manager = read<void*>(reinterpret_cast<const void*>(game + guiGlobal));
    if (!hasType(manager, 0x195f410)) return nullptr;
    const auto dialog = read<void*>(manager, 0x1e58);
    return hasType(dialog, 0x19cf888) ? dialog : nullptr;
}

bool ownsBitmap(const void* bitmap) {
    __try {
        const auto dialog = reticleDialog();
        return dialog && hasType(bitmap, 0x1b9f068) && read<void*>(bitmap, 0x10) == dialog &&
            (bitmap == read<void*>(dialog, 0x5e8) || bitmap == read<void*>(dialog, 0x5f8));
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool readAimPoint(Vec& point) {
    __try {
        const auto dialog = reticleDialog();
        if (!dialog) return false;
        const auto context = read<void*>(dialog, 0x1a8);
        if (!hasType(context, 0x1bd79a0)) return false;
        const auto agent = resolve(context, 0x60);
        if (!hasType(agent, 0x18ef900)) return false;
        const auto scene = resolve(agent, 0x160);
        if (!hasType(scene, 0x1aa2ea0)) return false;
        const auto count = read<unsigned>(scene, 0x2d0);
        const auto actors = read<void*>(scene, 0x300);
        if (!actors || count > 8) return false;

        for (unsigned i = 0; i < count; ++i) {
            const auto actor = resolve(actors, 16 * i);
            if (!hasType(actor, 0x1878d38)) continue; // P_AMICIA
            const auto move = read<void*>(actor, 0x2bd8);
            if (!hasType(move, 0x18ed3c8) || read<void*>(move, 0x520) != actor) continue;
            const auto machine = read<void*>(move, 0x530);
            if (!hasType(machine, 0x18c7fa8) || read<unsigned>(machine, 8) != 12) continue;
            const auto state = read<void*>(machine, 0x30);
            if (!hasType(state, 0x1874838) || read<void*>(state, 0x158) != move) continue;
            // The sling updates this point after its native raycast and target assistance.
            point = read<Vec>(state, 0x170);
            return true;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}

void* cameraForRoot(const void* root) {
    if (!hasType(root, 0x1ae6d18)) return nullptr;
    const auto entity = resolve(root, 0x68);
    const auto camera = entity ? read<void*>(entity, 0x110) : nullptr;
    return hasType(camera, 0x1a476e8) ? camera : nullptr;
}

enum class DrawAction { Original, Translate, Hide };

DrawAction getOrigin(const void* drawData, Vec aim, Vec& translatedOrigin) {
    __try {
        if (!hasType(drawData, 0x1b9ae30) || !(read<unsigned char>(drawData, 0xb2) & 2))
            return DrawAction::Original;
        const auto hudIndex = read<int>(drawData, 0xac);
        if (hudIndex != 8 && hudIndex != 9) return DrawAction::Original;

        const auto renderer = read<void*>(reinterpret_cast<const void*>(game + rendererGlobal));
        if (!hasType(renderer, 0x1a1bc28)) return DrawAction::Original;
        const auto root = read<void*>(renderer, 0x9c8);
        const auto roots = read<void*>(renderer, 0x9e0);
        const auto hudRoot = roots ? read<void*>(roots, size_t(hudIndex) * sizeof(void*)) : nullptr;
        const auto worldCamera = cameraForRoot(root);
        const auto hudCamera = cameraForRoot(hudRoot);
        if (!worldCamera || !hudCamera) return DrawAction::Original;

        const auto width = read<unsigned>(hudRoot, 0x20);
        const auto height = read<unsigned>(hudRoot, 0x24);
        if (!width || !height || width != read<unsigned>(root, 0x20) ||
            height != read<unsigned>(root, 0x24)) return DrawAction::Original;

        const auto xy = read<Corners>(drawData, 0x20);
        const float centerX = (xy.xy[0] + xy.xy[2] + xy.xy[4] + xy.xy[6]) / (4.f * width);
        const float centerY = (xy.xy[1] + xy.xy[3] + xy.xy[5] + xy.xy[7]) / (4.f * height);
        if (!(std::abs(centerX - .5f) < .02f && std::abs(centerY - .5f) < .02f))
            return DrawAction::Original;

        const auto origin = read<Vec>(drawData, 0x60);
        const auto right = read<Vec>(drawData, 0x70);
        const auto down = read<Vec>(drawData, 0x80);
        const Vec center{
            origin.x + right.x * centerX + down.x * centerY,
            origin.y + right.y * centerX + down.y * centerY,
            origin.z + right.z * centerX + down.z * centerY
        };

        const auto view = read<Matrix>(worldCamera, 0x350);
        const auto hudView = read<Matrix>(hudCamera, 0x350);
        const auto camera = SlingPlacement::Row(view, 3);
        const Vec ray{aim.x - camera.x, aim.y - camera.y, aim.z - camera.z};
        const auto range2 = SlingPlacement::Dot(ray, ray);
        if (!(range2 > .04f && range2 < 1000000.f)) return DrawAction::Original;
        if (!rigid(view) || !rigid(hudView)) return DrawAction::Original;
        if (SlingPlacement::Dot(ray, SlingPlacement::Row(view, 2)) <= .15f) return DrawAction::Hide;

        Vec delta{};
        if (!SlingPlacement::Place(view, hudView, aim, read<float>(worldCamera, 0x330),
                                  read<float>(hudCamera, 0x330), center, delta))
            return DrawAction::Original;

        translatedOrigin = {origin.x + delta.x, origin.y + delta.y, origin.z + delta.z};
        return DrawAction::Translate;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return DrawAction::Original;
    }
}

void bitmapHook(void* self, void* layoutContext, void* commandContext) {
    const bool previous = slingBitmap;
    slingBitmap = active.load(std::memory_order_relaxed) && ownsBitmap(self);
    __try {
        originalBitmap(self, layoutContext, commandContext);
    } __finally {
        slingBitmap = previous;
    }
}

void drawWithOrigin(void* context, void* drawData, void* commandContext, Vec origin) {
    auto position = reinterpret_cast<Vec*>(static_cast<char*>(drawData) + 0x60);
    const auto saved = *position;
    __try {
        *position = origin;
        originalSubmit(context, drawData, commandContext);
    } __finally {
        *position = saved;
    }
}

void submitHook(void* context, void* drawData, void* commandContext) {
    // The native call consumes and copies the geometry immediately.
    if (slingBitmap && reinterpret_cast<uintptr_t>(_ReturnAddress()) == game + afterSlingBitmapSubmit) {
        Vec aim{}, origin{};
        if (readAimPoint(aim)) {
            const auto action = getOrigin(drawData, aim, origin);
            if (action == DrawAction::Hide) return;
            if (action == DrawAction::Translate) {
                drawWithOrigin(context, drawData, commandContext, origin);
                if (print && !reported.exchange(true))
                    print("snapshot Sling reticle drawing at the native target point");
                return;
            }
        }
    }
    originalSubmit(context, drawData, commandContext);
}
}

bool Initialize(uintptr_t image, LogFn log) {
    game = image;
    print = log;
    auto bitmap = reinterpret_cast<void*>(game + drawAnimatedBitmap);
    auto submit = reinterpret_cast<void*>(game + submitBitmap);
    constexpr unsigned char bitmapSignature[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x18};
    constexpr unsigned char submitSignature[]{0x4c,0x89,0x44,0x24,0x18,0x55,0x53,0x56,0x41,0x54};
    if (memcmp(bitmap, bitmapSignature, sizeof(bitmapSignature)) ||
        memcmp(submit, submitSignature, sizeof(submitSignature))) return false;

    if (MH_CreateHook(bitmap, reinterpret_cast<void*>(bitmapHook),
                      reinterpret_cast<void**>(&originalBitmap)) != MH_OK) return false;
    if (MH_CreateHook(submit, reinterpret_cast<void*>(submitHook),
                      reinterpret_cast<void**>(&originalSubmit)) != MH_OK) {
        MH_RemoveHook(bitmap);
        return false;
    }
    return true;
}

void Active(bool trackedGameplay) {
    active.store(trackedGameplay, std::memory_order_relaxed);
}
}
