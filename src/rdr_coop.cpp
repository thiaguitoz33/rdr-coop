#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <main.h>
#include <types.h>
#include <enums.h>

#include "coop_live.hpp"
#include "rdr_native_vector.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <numbers>
#include <optional>
#include <atomic>
#include <mutex>
#include <span>
#include <string>
#include <type_traits>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <winver.h>

namespace {
using namespace coop;
using namespace coop::live;
constexpr float Rad = std::numbers::pi_v<float> / 180.f;
constexpr int FriendBlip = 325;
constexpr float HudTitleSize = 0.032f;
constexpr float HudBodySize = 0.022f;
constexpr float NameTagSize = 0.024f;
constexpr u64 StreamTimeout = 4000;

template<class Result, class... Arg>
Result native(UINT64 hash, Arg... args) {
    static_assert((std::is_trivially_copyable_v<Arg> && ...));
    static_assert(((sizeof(Arg) <= sizeof(UINT64)) && ...));
    nativeInit(hash);
    const auto push = [](auto arg) {
        UINT64 slot{};
        std::memcpy(&slot, &arg, sizeof(arg));
        nativePush64(slot);
    };
    (push(args), ...);
    const auto* result = nativeCall();
    if constexpr (!std::is_void_v<Result>) {
        static_assert(std::is_trivially_copyable_v<Result> && sizeof(Result) <= sizeof(UINT64));
        Result value{};
        if (result) std::memcpy(&value, result, sizeof(value));
        return value;
    }
}

namespace N {
constexpr UINT64 PlayerActor = 0xE8CFDD53;
constexpr UINT64 ActorValid = 0xBA6C3E92, IsPlayer = 0xB27E91E7;
constexpr UINT64 ActorEnum = 0x0B28E9EC, ActorEnumName = 0x990614C1;
constexpr UINT64 ActorVariation = 0xB54567B9, SetVariation = 0x7AB17813;
constexpr UINT64 SwitchPlayer = 0x95FBA0B0, RequestActor = 0xB0A79FEE, ActorLoaded = 0x7DF72579;
constexpr UINT64 CreateLayout = 0x6CA53214, CreateActor = 0x8D67F397, DestroyActor = 0x8BD21869;
// Player John/Jack are actor enums 0 and 1. CREATE_ACTOR_IN_LAYOUT cannot keep
// those enums, so the replica was coming out as laborer NPCs 172/173.
constexpr UINT64 CreatePlayerActor = 0x6A307D5F;
constexpr UINT64 DestroyLayout = 0xC1756F39, ObjectValid = 0xD7E7187B;
constexpr UINT64 Position = 0x99BD9D6F, Velocity = 0xAD6AF65C, Heading = 0x42DE39F0;
constexpr UINT64 SetHeading = 0xECE8520B, Teleport = 0x2D54B916;
constexpr UINT64 IsFrozen = 0x9C12BD5A, SetFrozen = 0x13E6B5EE;
constexpr UINT64 Invulnerable = 0xE38EF526, AllowBump = 0xC52B5F18;
constexpr UINT64 CanBump = 0xB9744BE7, NmBump = 0xEB7B0FAA;
constexpr UINT64 IsShooting = 0x4B441DC4, BlindFiring = 0x6396ABB7;
constexpr UINT64 AllowShooting = 0x937E1760, FireProjectile = 0x195A4286;
constexpr UINT64 GroundIntersection = 0x6AD8EEAF, SetDrawActor = 0xE6644CE5;
constexpr UINT64 Camera = 0x6B7677BF, CameraDirection = 0xBBD1078A, CameraPosition = 0x4A65F0B7;
constexpr UINT64 CameraUp = 0x94A10ECD, CameraFov = 0x7B302F36, CameraAspect = 0xCE01609D;
constexpr UINT64 UsingMouse = 0xFB46B5D6, RightMouse = 0x5598C970;
constexpr UINT64 PadIndex = 0x524F6981, ButtonDown = 0xC3297B50;
constexpr UINT64 AimAt = 0xAD3729AD, ClearTask = 0x16876A25, MoveTo = 0x8C574832;
constexpr UINT64 TaskStandStill = 0x6F80965D, DisablePerception = 0x8BBB7B12;
constexpr UINT64 SetWeaponReactions = 0x003D7C2F, SetWeaponReactionFlee = 0xBAF9D599;
constexpr UINT64 WeaponInHand = 0xA4B2016D, HasWeapon = 0x0D47CFBD;
constexpr UINT64 GiveWeapon = 0x6AA0EAF2, PutWeaponInHand = 0x8F4B473D, RemoveWeapon = 0xCB017277;
constexpr UINT64 IsGold = 0x6DBD1DDB, SetGold = 0xAE44869D;
constexpr UINT64 AddBlip = 0xEFB9362F, BlipValid = 0xDCC10BA9, RemoveBlip = 0xD8C3C1CD;
constexpr UINT64 BlipName = 0xDC249B12, Project = 0xBB3CDF72;
constexpr UINT64 IsPaused = 0x57246C02, UnpauseGame = 0x0BF2CD82;
constexpr UINT64 CutscenePlaying = 0xA61FA36B;
constexpr UINT64 HudIsFaded = 0x4EFFFC06, NamedScriptRunning = 0x4417C9F2;
constexpr UINT64 ActorFaction = 0x52E2A611, SetActorFaction = 0xCC63951A;
constexpr UINT64 FactionValid = 0x5E2F718D, FactionLawful = 0xB58013D7;
constexpr UINT64 IsPlayerControllable = 0x9613C2D0, SetPlayerControl = 0xD17AFCD8;
constexpr UINT64 IsRiding = 0xA6BBE769, GetActorsHorse = 0x8DDE894F, GetMount = 0xDD31EC4E;
constexpr UINT64 IsHorse = 0xDB0D0478, HorseFollow = 0xE44DCE87;
constexpr UINT64 ActorMountActor = 0xC28242F4, ActorDismountNow = 0x0666B436;
constexpr UINT64 SetNotoriety = 0x4B0D6152;
constexpr UINT64 IsCrouching = 0xF6BF4242, IsWeaponDrawn = 0xAB5FB5AC, IsDead = 0x0D798FFE;
constexpr UINT64 IsJumping = 0xDFF96719, IsOnGround = 0x709EC06C;
constexpr UINT64 ActorHealth = 0xF246F15D, ActorMaxHealth = 0xB69A84AF;
constexpr UINT64 SetActorHealth = 0xFA090024;
constexpr UINT64 LeftMouse = 0x7D4535A1;
constexpr UINT64 TaskCrouch = 0x616C803C, TaskDrawWeapon = 0xDB5F6B35;
// Intent-driven locomotion: the replica runs the engine's own movement task,
// so its walk cycle is produced by the game instead of reconstructed from
// teleports. TASK_OVERRIDE_SET_MOVESPEED_ABSOLUTE holds its ground speed at the
// peer's, and the anim phase lock keeps the stride running across updates.
constexpr UINT64 OverrideSpeed = 0xCE843315, ClearMoveType = 0x9B9C8628;
constexpr UINT64 AnimPhaseLock = 0xB03616C2, ReleasePhaseLock = 0xAEBAE989;
// Host world state: the engine clock as an opaque Time handle, applied verbatim,
// plus minutes only to decide whether a correction is worth a visible jump.
constexpr UINT64 GetTimeOfDay = 0x4E1DE7A5, SetTimeOfDay = 0xAD03186C;
constexpr UINT64 TimeMinutes = 0x7C3D1193;
constexpr UINT64 GetWeather = 0xEA026ED9, SetWeather = 0x456D7F38;
constexpr UINT64 FindNearestDoor = 0x9CB5372B, DoorValid = 0x7F0F079B;
constexpr UINT64 DoorLocked = 0x19FB9518, DoorOpened = 0x211DD9D2;
constexpr UINT64 DoorOpening = 0x52BB0836, DoorClosed = 0x48659CD7, DoorClosing = 0xCBA9F32C;
constexpr UINT64 SetDoorLock = 0x184924E2;
constexpr UINT64 OpenDoorDirection = 0xAACB4435, SetDoorCurrentSpeed = 0x5BCFC899;
constexpr UINT64 CloseDoor = 0x075B1736, CloseDoorFast = 0xFEEC0767;
constexpr UINT64 EnableAmbientSpawning = 0xA8ADCAEB, DestroyAmbientActors = 0xB09D5B43;
constexpr UINT64 KillActor = 0x8B08ECA2;
constexpr UINT64 CreateVolumeInLayout = 0xA17311E4, IsVolumeValid = 0xBC33CEB5;
constexpr UINT64 DestroyVolume = 0x8CAB944F, CreateObjectSet = 0x921B5F2B;
constexpr UINT64 IsObjectSetValid = 0x552189FD, GetObjectSetSize = 0xE09DE8A0;
constexpr UINT64 GetIndexedObjectInObjectSet = 0x50D39153, DestroyObjectSet = 0x3A71A589;
constexpr UINT64 LocatePhysInsts = 0xC5E372BC, GetObjectModelName = 0x5C4262F9;
constexpr UINT64 GetObjectPosition = 0x31201B4C, GetObjectOrientation = 0x27B7D6D6;
constexpr UINT64 SetObjectPosition = 0xC5D796F8, SetObjectOrientation = 0xC8A4EE74;
constexpr UINT64 GetPropVelocity = 0x5AEA8801, SetPropVelocity = 0x28425D8C;
constexpr UINT64 CreateProp = 0xE351587D;
}

std::atomic_bool menuVisibleForInput{};
std::atomic_bool addressEditingForInput{};
std::atomic_bool textInputForInput{};
std::atomic_bool multiplayerForInput{};
std::atomic_bool blockPauseKeysForInput{};   // hide Esc and M from the game (pause menu and map)
std::array<std::atomic_bool, 256> consumedMenuKeys{};
HHOOK menuKeyboardHook{};
HHOOK menuMouseHook{};
DWORD menuKeyboardThread{};
HMODULE pluginModule{};

bool valid(Actor actor) { return actor && native<BOOL>(N::ActorValid, actor); }
bool playerStoryModel(int model) { return model == 0 || model == 1; }

// pause.c reads Global_54086[0]=money, [1]=honor, [3]=fame and writes fame with
// SET_PLAYER_CURRENT_NOTORIETY. Money, honor and bounty stay on each machine.
constexpr int StatsGlobal = 54086, StatMoney = 0, StatHonor = 1, StatFame = 3;

std::optional<float> readStoryStat(int index) {
    auto* slot = getGlobalPtr(StatsGlobal + index);
    if (!slot) return {};
    float value{};
    std::memcpy(&value, slot, sizeof(value));
    if (!std::isfinite(value)) return {};
    return value;
}

std::optional<i16> readFame() {
    const auto value = readStoryStat(StatFame);
    if (!value || *value < 0.f || *value > 10000.f) return {};
    return static_cast<i16>(std::lround(*value));
}

void writeFame(i16 fame) {
    if (fame < 0 || fame > 10000) return;
    const float value = static_cast<float>(fame);
    native<int>(N::SetNotoriety, 0, value);
    if (auto* slot = getGlobalPtr(StatsGlobal + StatFame))
        std::memcpy(slot, &value, sizeof(value));
}

bool horseAlive(Actor horse) {
    return valid(horse) && native<BOOL>(N::IsHorse, horse) && !native<BOOL>(N::IsDead, horse);
}

// GET_WEAPON_CATEGORY_FROM_ENUM is listed in NativeDB but its hash is absent
// from this RDR.exe, so replica shots map eWeaponEnum to eWeaponCategory here.
int weaponCategory(int weapon) {
    if (weapon >= 0 && weapon <= 3) return 39;    // pistol
    if (weapon >= 4 && weapon <= 7) return 40;    // revolver
    if (weapon >= 8 && weapon <= 11) return 41;   // repeater
    if (weapon >= 12 && weapon <= 14) return 42;  // rifle
    if (weapon >= 15 && weapon <= 18) return 43;  // shotgun
    if (weapon >= 19 && weapon <= 20) return 44;  // sniper
    if (weapon == 23 || weapon == 24) return 47;  // thrown exploding
    if (weapon == 25 || weapon == 29) return 48;  // thrown
    if (weapon == 30) return 52;                  // bow
    if (weapon == 31) return 42;                  // antitank rifle
    if (weapon == 34) return 43;                  // blunderbuss
    if (weapon >= 35 && weapon <= 37) return 48;  // zombie thrown
    return -1;
}
std::optional<u16> actorHealthPermille(Actor actor) {
    if (!valid(actor)) return {};
    const auto maximum = native<float>(N::ActorMaxHealth, actor);
    const auto health = native<float>(N::ActorHealth, actor);
    if (!std::isfinite(maximum) || maximum <= 0.f || !std::isfinite(health)) return {};
    return static_cast<u16>(std::lround(std::clamp(health / maximum, 0.f, 1.f) * 1000.f));
}

bool setActorHealthPermille(Actor actor, u16 health, bool onlyDecrease) {
    if (!valid(actor) || health > 1000) return false;
    const auto maximum = native<float>(N::ActorMaxHealth, actor);
    const auto current = native<float>(N::ActorHealth, actor);
    if (!std::isfinite(maximum) || maximum <= 0.f || !std::isfinite(current)) return false;
    const auto target = maximum * (static_cast<float>(health) / 1000.f);
    if (onlyDecrease && target >= current) return true;
    native<void>(N::SetActorHealth, actor, target);
    return true;
}

Actor playerActor() {
    // On this PC build the handler reads the local story controller directly.
    // GET_LOCAL_SLOT looks for a network slot, which is absent in Story Mode.
    const auto actor = native<Actor>(N::PlayerActor);
    return valid(actor) ? actor : 0;
}

Vector3 readVector(UINT64 method, int handle) {
    NativeVector buffer;
    native<void>(method, handle, buffer.data());
    return buffer.result();
}

Vector3 position(Actor actor) { return readVector(N::Position, actor); }

// GET_CAMERA_DIRECTION on this build returns the vector from the look-at point
// TOWARD the camera, i.e. the REVERSE of the way the camera looks. Measured from
// the log of a play session: in 46 of 46 samples the player, who is plainly in
// front of the camera, sat about 3.7 m "behind" it along the reported vector, and
// with the vector negated a pinhole projection matched the game's own world-to-
// screen native to 0.001 in every comparable sample. Anything that needs the way
// the camera looks must go through this function.
Vector3 cameraForward(Cam cam) {
    const auto reported = readVector(N::CameraDirection, cam);
    return {-reported.x, -reported.y, -reported.z};
}

bool finite(Vector3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

float distanceSquared(Vector3 a, Vector3 b) {
    const auto x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return x*x + y*y + z*z;
}

Vector3 patrolGround(Vector3 target, float nearbyHeight) {
    // The target build takes a position, a ray length, and two vector outputs.
    // Start near the actor's current level so roofs above it cannot win the ray.
    NativeVector start({target.x, nearbyHeight + 0.6f, target.z});
    NativeVector hit, normal;
    if (native<BOOL>(N::GroundIntersection, start.data(), 2.4f, hit.data(), normal.data())) {
        const auto ground = hit.result();
        if (finite(ground) && std::abs(ground.y - nearbyHeight) <= 1.4f)
            target.y = ground.y + 0.04f;
    }
    return target;
}

int outfit(Actor actor, int model) {
    const auto value = native<int>(N::ActorVariation, actor);
    return model != 0 && model != 1 && value < 0 ? 0 : value;
}

u16 characterOf(Actor actor) {
    if (!actor) return NoCharacter;
    const auto model = native<int>(N::ActorEnum, actor);
    const auto variation = outfit(actor, model);
    for (u16 i = 0; i < Characters.size(); ++i)
        if (Characters[i].model == model && Characters[i].outfit == variation) return i;
    return NoCharacter;
}

const char* characterName(u16 id) {
    return id < Characters.size() ? Characters[id].name : "Unlisted outfit";
}

template<class... Args>
void log(const std::filesystem::path& path, const char* format, Args... args) {
    FILE* file{};
    if (_wfopen_s(&file, path.c_str(), L"ab") != 0 || !file) return;
    char line[512]{};
    const int count = sprintf_s(line, format, args...);
    if (count > 0) {
        char entry[600]{};
        const int length = sprintf_s(entry, "[%lu] %s\r\n", GetCurrentProcessId(), line);
        if (length > 0) fwrite(entry, 1, static_cast<std::size_t>(length), file);
    }
    fclose(file);
}

bool correctBuild(const std::filesystem::path& image) {
    DWORD ignored{};
    const auto size = GetFileVersionInfoSizeW(image.c_str(), &ignored);
    if (!size) return false;
    std::vector<std::byte> bytes(size);
    if (!GetFileVersionInfoW(image.c_str(), 0, size, bytes.data())) return false;
    void* value{};
    UINT length{};
    if (!VerQueryValueW(bytes.data(), L"\\", &value, &length) ||
        length < sizeof(VS_FIXEDFILEINFO)) return false;
    const auto& version = *static_cast<const VS_FIXEDFILEINFO*>(value);
    // The full build in the string resource exceeds the fixed field width.
    if (version.dwSignature != 0xFEEF04BD || version.dwFileVersionMS != 0x00010000 ||
        version.dwFileVersionLS != ((42u << 16) | (TargetBuild & 0xffffu))) return false;
    struct Translation { WORD language, codePage; };
    if (!VerQueryValueW(bytes.data(), L"\\VarFileInfo\\Translation", &value, &length)) return false;
    const auto* translations = static_cast<const Translation*>(value);
    const auto count = length / sizeof(Translation);
    for (std::size_t i = 0; i < count; ++i) {
        wchar_t query[64]{};
        swprintf_s(query, L"\\StringFileInfo\\%04x%04x\\FileVersion",
                   translations[i].language, translations[i].codePage);
        constexpr std::wstring_view expected = L"1.0.42.49788435";
        if (!VerQueryValueW(bytes.data(), query, &value, &length) || length < expected.size() + 1)
            continue;
        const auto* text = static_cast<const wchar_t*>(value);
        if (std::wstring_view(text, expected.size()) == expected && text[expected.size()] == L'\0')
            return true;
    }
    return false;
}

class Replica {
public:
    Actor actor() const { return actor_; }
    Actor mountActor() const { return mountActor_; }
    bool dead() const { return actor_ && valid(actor_) && native<BOOL>(N::IsDead, actor_); }
    void setPeerDown(bool down) { peerDown_ = down; }
    void noteShot(i16 weapon) { pendingShot_ = weapon; }
    bool applyHealth(u16 health) {
        if (!actor_ || !valid(actor_)) return false;
        if (health == 0) {
            setActorHealthPermille(actor_, 0, false);
            if (!native<BOOL>(N::IsDead, actor_)) native<void>(N::KillActor, actor_);
            lastRemoteHealth_ = 0;
            return true;
        }
        if (native<BOOL>(N::IsDead, actor_)) return false;
        if (!setActorHealthPermille(actor_, health, false)) return false;
        lastRemoteHealth_ = health;
        return true;
    }

    void reset() {
        clearActor();
        if (layout_ && native<BOOL>(N::ObjectValid, layout_)) native<void>(N::DestroyLayout, layout_);
        layout_ = 0;
        pendingModel_ = -1;
        retry_ = requestAt_ = 0;
        attachmentKnown_ = false;
        pendingShot_ = NoWeapon;
        peerDown_ = false;
        lastAimYaw_ = lastAimPitch_ = 0.f;
    }

    void update(u64 now, const RenderPose& pose, const RenderPose* mountPose,
                const Sample& state, Actor local, Actor relayedMount,
                Vector3 localPos, UdpSession& network, const char* tag,
                const std::filesystem::path& path) {
        Vector3 dst{pose.position[0], pose.position[1], pose.position[2]};
        if (!local || !valid(local) || !finite(localPos) || !finite(dst) ||
            (dst.x == 0.f && dst.y == 0.f && dst.z == 0.f) ||
            distanceSquared(dst, localPos) > 160.f * 160.f) {
            if (peerDown_ || dead()) return;
            if (actor_ || layout_) {
                const bool tooFar = local && valid(local) && finite(localPos) && finite(dst) &&
                                 distanceSquared(dst, localPos) > 160.f * 160.f;
                log(path, "Replica hidden: %s", tooFar ? "partner is more than 160 m away"
                                                    : "no local actor or no valid partner position");
                reset();
            }
            return;
        }
        if (actor_ && (!valid(actor_) || actor_ == local)) {
            if (peerDown_ || dead()) {
                log(path, "Replica corpse kept (handle %d valid %d); peer down %d", actor_,
                    valid(actor_) ? 1 : 0, peerDown_ ? 1 : 0);
                if (!valid(actor_)) actor_ = 0;
                return;
            }
            log(path, "Replica actor %d went stale (valid %d, local %d); respawning in 600 ms", actor_,
                valid(actor_) ? 1 : 0, local);
            reset();
            respawnAt_ = now + 600;
        }
        if (!actor_ && peerDown_) return;
        const float heading = 2.f * std::atan2(pose.rotation[1], pose.rotation[3]) / Rad;
        const bool solo = (pose.flags & TestPartner) != 0;
        const bool attachmentChanged = attachmentKnown_ &&
                                       pose.attachmentRevision != attachmentRevision_;
        attachmentKnown_ = true;
        attachmentRevision_ = pose.attachmentRevision;
        // Without this the spawn path re-runs on the next frame and every
        // attempt leaks a handle before the previous one is destroyed.
        if (!actor_ && now < respawnAt_) return;
        if (!actor_ || model_ != state.model) {
            if (solo) dst = patrolGround(dst, localPos.y);
            if (!load(now, state.model, state.variation, dst, heading, local, tag, path)) return;
        } else if (variation_ != state.variation) {
            // An outfit change is a variation write, not a respawn: the actor,
            // its blip, its weapon and its task state all survive it.
            native<void>(N::SetVariation, actor_, int(state.variation));
            variation_ = state.variation;
        }
        if (now >= nextDiag_) {
            nextDiag_ = now + 5000;
            const auto here = position(actor_);
            log(path, "replica handle %d ped %d/%d valid %d model %d outfit %d crouch %d drawn %d distance %.1f",
                actor_, model_, variation_, valid(actor_) ? 1 : 0,
                native<int>(N::ActorEnum, actor_), native<int>(N::ActorVariation, actor_),
                crouched_ ? 1 : 0, drawn_ ? 1 : 0,
                finite(here) ? std::sqrt(distanceSquared(here, localPos)) : -1.f);
        }
        const auto actual = position(actor_);
        if (solo) {
            updateWeapon(now, NoWeapon, false);
            if (finite(actual) && now >= nextMove_) {
                nextMove_ = now + 450;
                dst = patrolGround(dst, actual.y);
                const auto horizontal = std::hypot(actual.x - dst.x, actual.z - dst.z);
                if (horizontal > 0.38f) {
                    if (standing_) native<void>(N::ClearTask, actor_);
                    NativeVector destination(dst);
                    native<void>(N::MoveTo, actor_, destination.data(), 1);
                    moving_ = true;
                    standing_ = false;
                } else {
                    if (moving_) native<void>(N::ClearTask, actor_);
                    moving_ = false;
                    if (!standing_) {
                        native<void>(N::TaskStandStill, actor_, -1.f, 0, 0);
                        standing_ = true;
                    }
                }
            }
            return;
        }
        if (native<BOOL>(N::IsDead, actor_)) return;
        if (const auto health = actorHealthPermille(actor_)) {
            if (*health < lastRemoteHealth_) {
                if (network.queueEvent(EventKind::Damage, static_cast<i16>(*health), 0))
                    lastRemoteHealth_ = *health;
            } else if (*health > lastRemoteHealth_) {
                lastRemoteHealth_ = *health;
            }
        }
        const bool horseExpected = (pose.attachmentRevision != 0) || (state.activity & HorsePresent);
        const bool horsePresent = mountPose && mountPose->model >= 0 && horseExpected;
        if (horsePresent) {
            // A missing horse must not freeze the rider. Keep driving the
            // player pose while the mount streams, retries, or fails to spawn.
            const bool mountReady = updateMount(now, *mountPose, relayedMount, attachmentChanged,
                                                local, path);
            if (mountReady && pose.attachmentRevision) {
                if (!attached_) {
                    native<void>(N::ActorMountActor, actor_, mountActor_);
                    attached_ = true;
                    nextMountAttach_ = now + 500;
                } else if (now >= nextMountAttach_ &&
                           !native<BOOL>(N::IsRiding, actor_)) {
                    native<void>(N::ActorMountActor, actor_, mountActor_);
                    nextMountAttach_ = now + 500;
                }
                updateWeapon(now, state.weapon, (state.pose.flags & GoldWeapon) != 0);
                lastAimYaw_ = pose.aimYaw;
                lastAimPitch_ = pose.aimPitch;
                lastAimFrom_ = dst;
                firePendingShot(path);
                return;
            }
            if (attached_ && valid(actor_) && !pose.attachmentRevision) {
                native<void>(N::ActorDismountNow, actor_);
                attached_ = false;
            }
        } else if (!horseExpected && (attached_ || mountActor_)) {
            clearMount();
        } else if (horseExpected && attached_ && valid(actor_) && !pose.attachmentRevision) {
            native<void>(N::ActorDismountNow, actor_);
            attached_ = false;
        }
        const bool aims = (pose.flags & Aiming) && state.weapon >= 0;
        const bool frozen = (pose.flags & Frozen) != 0;
        const auto& velocity = state.pose.velocityCms;
        const float vx = velocity[0] * 0.01f, vz = velocity[2] * 0.01f;
        const float speed = std::hypot(vx, vz);
        const bool crouch = (state.activity & Crouched) != 0;
        const float errorSquared = finite(actual) ? distanceSquared(actual, dst) : 0.f;
        const float errorDist = std::sqrt(errorSquared);
        constexpr float ExtremeDesync = 9.f;
        const float localGap = finite(actual) ? std::sqrt(distanceSquared(actual, localPos)) : 99.f;
        const bool contact = localGap < 1.45f;
        const bool snapped = errorSquared > ExtremeDesync * ExtremeDesync;
        if (snapped) {
            native<void>(N::ClearTask, actor_);
            moving_ = standing_ = false;
            hasTarget_ = false;
            nextMove_ = now;
            NativeVector destination(dst);
            native<void>(N::Teleport, actor_, destination.data(), FALSE, FALSE, FALSE);
            if (now >= nextSnapLog_) {
                nextSnapLog_ = now + 3000;
                log(path, "replica extreme resync %.1f m", errorDist);
            }
        }
        const bool moves = !frozen && (speed > 0.25f || errorDist > 0.55f);
        if (moving_ && !moves) {
            native<void>(N::ClearTask, actor_);
            native<void>(N::ClearMoveType, actor_);
            moving_ = standing_ = false;
            hasTarget_ = false;
            nextMove_ = now;
        }
        const float desiredSpeed = std::clamp(
            speed + (errorDist > 0.45f ? errorDist * 1.8f : 0.f), 0.6f, 10.f);
        const int gait = crouch ? 1 : desiredSpeed > 3.8f ? 3 : desiredSpeed > 1.65f ? 2 : 1;
        const Vector3 lead{dst.x + vx * 0.40f, dst.y, dst.z + vz * 0.40f};
        const bool reissue = moves && (!moving_ || gait != gait_ || !hasTarget_ ||
                                       now >= nextMove_ || errorDist > 1.0f ||
                                       distanceSquared(lead, moveTarget_) > 0.15f * 0.15f);
        if (reissue) {
            if (standing_) native<void>(N::ClearTask, actor_);
            NativeVector destination(lead);
            native<void>(N::MoveTo, actor_, destination.data(), gait);
            lastSpeed_ = desiredSpeed;
            native<void>(N::OverrideSpeed, actor_, lastSpeed_);
            moveTarget_ = lead;
            gait_ = gait;
            hasTarget_ = true;
            nextMove_ = now + 80;
            standing_ = false;
        } else if (moves && std::abs(desiredSpeed - lastSpeed_) > 0.15f) {
            lastSpeed_ = desiredSpeed;
            native<void>(N::OverrideSpeed, actor_, lastSpeed_);
        } else if (!moves && !standing_ && !contact) {
            native<void>(N::TaskStandStill, actor_, -1.f, 0, 0);
            standing_ = true;
        } else if (!moves && contact && standing_) {
            native<void>(N::ClearTask, actor_);
            standing_ = false;
        }
        moving_ = moves;

        const float headingThreshold = moves && !aims ? 8.f : 0.5f;
        if (!std::isfinite(lastHeading_) ||
            std::abs(std::remainder(heading - lastHeading_, 360.f)) > headingThreshold) {
            native<void>(N::SetHeading, actor_, heading, FALSE);
            lastHeading_ = heading;
        }

        if ((native<BOOL>(N::IsFrozen, actor_) != FALSE) != frozen)
            native<void>(N::SetFrozen, actor_, BOOL(frozen));

        updateWeapon(now, state.weapon, (state.pose.flags & GoldWeapon) != 0);
        // Task sync: the peer's posture and draw state drive the same engine
        // tasks the game would use for them, instead of being approximated by
        // a gait number alone.
        if (crouch != crouched_ && now >= nextPosture_) {
            nextPosture_ = now + 700;
            native<void>(N::TaskCrouch, actor_, BOOL(crouch));
            crouched_ = crouch;
        }
        const bool drawn = (state.activity & Drawn) != 0 && weapon_ >= 0;
        if (drawn != drawn_ && now >= nextDraw_) {
            nextDraw_ = now + 500;
            native<void>(N::TaskDrawWeapon, actor_, BOOL(drawn));
            drawn_ = drawn;
        }
        const bool aiming = (pose.flags & Aiming) && weapon_ >= 0;
        lastAimYaw_ = pose.aimYaw;
        lastAimPitch_ = pose.aimPitch;
        lastAimFrom_ = dst;
        if (aiming && now >= nextAim_) {
            nextAim_ = now + 83;
            const auto pitch = pose.aimPitch * Rad;
            const auto yaw = pose.aimYaw * Rad;
            NativeVector target({dst.x + std::cos(yaw) * std::cos(pitch) * 25.f,
                           dst.y + 1.45f + std::sin(pitch) * 25.f,
                           dst.z + std::sin(yaw) * std::cos(pitch) * 25.f});
            native<void>(N::AimAt, actor_, target.data(), 0.22f);
        }
        aiming_ = aiming;
        firePendingShot(path);
    }

    // Wanted/bounty experiments. By default this only logs which faction the game gave the
    // replica, because the faction decides whether hurting it counts as a crime. With
    // [Law] ReplicaFaction=<id> in RDRCoop.ini the replica is moved to that faction, and with
    // [Law] Dump=1 the valid faction ids are listed once ("*" = lawful to attack).
    void configureLaw(int faction, bool dump) {
        lawFaction_ = faction;
        lawDump_ = dump;
    }

private:
    void clearMount() {
        if (attached_ && valid(actor_)) native<void>(N::ActorDismountNow, actor_);
        attached_ = false;
        if (ownsMount_ && valid(mountActor_) && !native<BOOL>(N::IsPlayer, mountActor_))
            native<void>(N::DestroyActor, mountActor_);
        mountActor_ = 0;
        ownsMount_ = false;
        mountModel_ = pendingMountModel_ = -1;
        mountAttachmentRevision_ = 0;
        mountMoving_ = mountStanding_ = false;
        mountRequestAt_ = mountRetry_ = nextMountMove_ = nextMountAttach_ = 0;
        mountHeading_ = NAN;
    }

    bool updateMount(u64 now, const RenderPose& pose, Actor relayedMount, bool attachmentChanged,
                     Actor local, const std::filesystem::path& path) {
        if (!knownModel(pose.model)) return false;
        Vector3 dst{pose.position[0], pose.position[1], pose.position[2]};
        if (!finite(dst) || (dst.x == 0.f && dst.y == 0.f && dst.z == 0.f))
            return false;
        const float heading = 2.f * std::atan2(pose.rotation[1], pose.rotation[3]) / Rad;
        const bool validRelayed = valid(relayedMount) && relayedMount != local &&
                                  relayedMount != actor_ && !native<BOOL>(N::IsPlayer, relayedMount);
        if (validRelayed && mountActor_ != relayedMount) {
            clearMount();
            mountActor_ = relayedMount;
            ownsMount_ = false;
            mountModel_ = pose.model;
            mountAttachmentRevision_ = pose.attachmentRevision;
        }
        if (attachmentChanged || mountModel_ != pose.model ||
            (mountAttachmentRevision_ && mountAttachmentRevision_ != pose.attachmentRevision))
            clearMount();
        if (mountActor_ && (!valid(mountActor_) || mountActor_ == local ||
                            mountActor_ == actor_ || native<BOOL>(N::IsPlayer, mountActor_)))
            clearMount();
        if (!mountActor_) {
            if (validRelayed) {
                mountActor_ = relayedMount;
                ownsMount_ = false;
                mountModel_ = pose.model;
                mountAttachmentRevision_ = pose.attachmentRevision;
            } else {
                if (pendingMountModel_ != pose.model) {
                    pendingMountModel_ = pose.model;
                    mountRequestAt_ = now;
                    mountRetry_ = 0;
                    native<void>(N::RequestActor, int(pose.model), TRUE, FALSE);
                    log(path, "Requested remote mount model %d", pose.model);
                }
                if (now < mountRetry_) return false;
                if (!native<BOOL>(N::ActorLoaded, int(pose.model), 0)) {
                    if (now - mountRequestAt_ >= StreamTimeout) {
                        mountRequestAt_ = now;
                        mountRetry_ = now + 1000;
                        native<void>(N::RequestActor, int(pose.model), TRUE, FALSE);
                        log(path, "Remote mount model %d streaming timeout", pose.model);
                    }
                    return false;
                }
                if (!layout_ || !native<BOOL>(N::ObjectValid, layout_)) {
                    layout_ = native<Layout>(N::CreateLayout, "RDRCoopReplicaLayout");
                    if (!layout_) {
                        mountRetry_ = now + 1000;
                        log(path, "CREATE_LAYOUT failed while spawning remote mount");
                        return false;
                    }
                }
                mountActor_ = native<Actor>(N::CreateActor, layout_, "RDRCoopRemoteMount",
                    int(pose.model), Vector2{dst.x, dst.y}, dst.z, Vector2{0, heading}, 0.f);
                if (!valid(mountActor_) || mountActor_ == local || mountActor_ == actor_ ||
                    native<BOOL>(N::IsPlayer, mountActor_)) {
                    mountActor_ = 0;
                    mountRetry_ = now + 1000;
                    log(path, "Remote mount spawn rejected for model %d", pose.model);
                    return false;
                }
                ownsMount_ = true;
                mountModel_ = pose.model;
                mountAttachmentRevision_ = pose.attachmentRevision;
                native<void>(N::SetDrawActor, mountActor_, TRUE);
                native<void>(N::ClearTask, mountActor_);
                native<void>(N::DisablePerception, mountActor_);
                native<void>(N::TaskStandStill, mountActor_, -1.f, 0, 0);
                mountStanding_ = true;
                mountMoving_ = false;
                mountHeading_ = NAN;
                nextMountMove_ = now;
            }
        }

        const auto actual = position(mountActor_);
        if (!finite(actual)) return false;
        const float vx = pose.velocity[0], vz = pose.velocity[2];
        const float speed = std::hypot(vx, vz);
        const float errorSquared = distanceSquared(actual, dst);
        const float errorDist = std::sqrt(errorSquared);
        const bool moves = speed > 0.30f || errorDist > 0.8f;
        const bool snapped = errorSquared > 9.f * 9.f;
        if (snapped) {
            native<void>(N::ClearTask, mountActor_);
            mountMoving_ = mountStanding_ = false;
            nextMountMove_ = now;
            NativeVector destination(dst);
            native<void>(N::Teleport, mountActor_, destination.data(), FALSE, FALSE, FALSE);
        }
        if (moves && (!mountMoving_ || now >= nextMountMove_)) {
            if (mountStanding_) native<void>(N::ClearTask, mountActor_);
            NativeVector destination({dst.x + vx * 0.45f, dst.y, dst.z + vz * 0.45f});
            const float desired = std::clamp(speed + (errorDist > 0.8f ? errorDist : 0.f), 1.f, 14.f);
            const int gait = desired > 4.5f ? 3 : desired > 2.0f ? 2 : 1;
            native<void>(N::MoveTo, mountActor_, destination.data(), gait);
            native<void>(N::OverrideSpeed, mountActor_, desired);
            nextMountMove_ = now + 120;
            mountStanding_ = false;
        } else if (!moves && !mountStanding_) {
            native<void>(N::TaskStandStill, mountActor_, -1.f, 0, 0);
            mountStanding_ = true;
        }
        mountMoving_ = moves;
        if (!std::isfinite(mountHeading_) ||
            std::abs(std::remainder(heading - mountHeading_, 360.f)) > (moves ? 20.f : 0.5f)) {
            native<void>(N::SetHeading, mountActor_, heading, FALSE);
            mountHeading_ = heading;
        }
        return true;
    }

    void removeBlip() {
        if (blip_ && native<BOOL>(N::BlipValid, blip_)) native<void>(N::RemoveBlip, blip_);
        blip_ = 0;
    }

    void clearActor() {
        clearMount();
        removeBlip();
        if (actor_ && actor_ != playerActor())
            native<void>(N::DestroyActor, actor_);
        actor_ = 0;
        pendingShot_ = NoWeapon;
        model_ = variation_ = pendingModel_ = -1;
        weapon_ = NoWeapon;
        aiming_ = gold_ = moving_ = crouched_ = drawn_ = false;
        standing_ = false;
        hasTarget_ = phaseLocked_ = false;
        gait_ = 1;
        moveTarget_ = {};
        nextAim_ = nextEquip_ = nextMove_ = nextPosture_ = nextDraw_ = 0;
        lastHeading_ = NAN;
        lastRemoteHealth_ = 1000;
    }

    bool load(u64 now, i16 model, i16 variation, Vector3 dst, float heading, Actor local,
              const char* tag, const std::filesystem::path& path) {
        const char* label = characterLabel(model, variation);
        if (model != pendingModel_) {
            pendingModel_ = model;
            requestAt_ = now;
            retry_ = 0;
            native<void>(N::RequestActor, int(model), TRUE, FALSE);
            log(path, "Requested remote ped %s (%d / %d)", label, model, variation);
        }
        if (now < retry_) return false;
        if (!native<BOOL>(N::ActorLoaded, int(model), 0)) {
            if (now - requestAt_ >= StreamTimeout) {
                log(path, "Remote model streaming timeout for %s", label);
                requestAt_ = now;
                retry_ = now + 1000;
                native<void>(N::RequestActor, int(model), TRUE, FALSE);
            }
            return false;
        }

        if (!layout_ || !native<BOOL>(N::ObjectValid, layout_)) {
            layout_ = native<Layout>(N::CreateLayout, "RDRCoopReplicaLayout");
            if (!layout_) {
                retry_ = now + 1000;
                log(path, "CREATE_LAYOUT returned zero");
                return false;
            }
        }
        const char* name = actor_ && alternate_ ? "RDRCoopRemoteA" : "RDRCoopRemoteB";
        Actor spawned{};
        bool usedPlayerActor = false;
        if (playerStoryModel(model)) {
            spawned = native<Actor>(N::CreatePlayerActor, layout_, name, int(model),
                                    Vector2{dst.x, dst.y}, dst.z, Vector2{0, heading}, 0.f,
                                    int(variation));
            usedPlayerActor = valid(spawned) && spawned != local;
            if (!usedPlayerActor) {
                log(path, "Player replica spawn failed for %s. Handle %d; falling back",
                    label, spawned);
                spawned = 0;
            }
        }
        if (!spawned) {
            spawned = native<Actor>(N::CreateActor, layout_, name, int(model),
                                    Vector2{dst.x, dst.y}, dst.z, Vector2{0, heading}, 0.f);
        }
        if (!valid(spawned) || spawned == local) {
            retry_ = now + 1000;
            log(path, "Remote spawn rejected for %s. Handle %d", label, spawned);
            return false;
        }
        // Variation is best effort. Destroying the actor and retrying because
        // the outfit did not read back exactly turned into an endless
        // spawn/destroy loop for outfits this build cannot express.
        if (outfit(spawned, int(model)) != variation)
            native<void>(N::SetVariation, spawned, int(variation));
        const int actualModel = native<int>(N::ActorEnum, spawned);
        const int actualOutfit = outfit(spawned, int(model));
        if ((actualModel != model || actualOutfit != variation) && reported_ != model) {
            reported_ = model;
            log(path, "Remote %s clamped to model %d outfit %d (asked %d / %d); keeping actor",
                label, actualModel, actualOutfit, model, variation);
        }
        clearActor();
        actor_ = spawned;
        model_ = model;
        variation_ = variation;
        lastRemoteHealth_ = actorHealthPermille(actor_).value_or(1000);
        alternate_ = !alternate_;
        native<void>(N::Invulnerable, actor_, FALSE);
        native<void>(N::AllowBump, actor_, TRUE);
        native<void>(N::CanBump, actor_, TRUE);
        native<void>(N::NmBump, actor_, TRUE);
        native<void>(N::AllowShooting, actor_, TRUE);
        native<void>(N::SetDrawActor, actor_, TRUE);
        native<void>(N::SetHeading, actor_, heading, FALSE);
        native<void>(N::ClearTask, actor_);
        native<void>(N::DisablePerception, actor_);
        native<void>(N::SetWeaponReactions, actor_, FALSE);
        native<void>(N::SetWeaponReactionFlee, actor_, FALSE);
        native<void>(N::TaskStandStill, actor_, -1.f, 0, 0);
        moving_ = false;
        standing_ = true;
        const int playerFaction = native<int>(N::ActorFaction, local);
        if (native<BOOL>(N::FactionValid, playerFaction))
            native<void>(N::SetActorFaction, actor_, playerFaction);
        blip_ = native<Blip>(N::AddBlip, actor_, FriendBlip, 0.9f, 2, 0);
        if (blip_ && native<BOOL>(N::BlipValid, blip_)) native<void>(N::BlipName, blip_, tag);
        respawnAt_ = 0;
        nextDiag_ = now + 5000;
        log(path, "Spawned %s (%d / %d) as handle %d, blip %d, player %d model %d faction %d%s",
            label, model, variation, actor_, blip_,
            native<BOOL>(N::IsPlayer, actor_) ? 1 : 0, native<int>(N::ActorEnum, actor_),
            native<int>(N::ActorFaction, actor_), usedPlayerActor ? " via player actor" : "");
        lawProbe(local, path);
        return true;
    }

    void lawProbe(Actor local, const std::filesystem::path& path) {
        if (lawFaction_ >= 0 && native<BOOL>(N::FactionValid, lawFaction_)) {
            native<void>(N::SetActorFaction, actor_, lawFaction_);
            log(path, "Law: replica moved to faction %d ([Law] ReplicaFaction)", lawFaction_);
        }
        if (lawLogs_ >= 4) return;
        ++lawLogs_;
        const int replicaFaction = native<int>(N::ActorFaction, actor_);
        const int playerFaction = native<int>(N::ActorFaction, local);
        const auto lawful = [](int faction) {
            return native<BOOL>(N::FactionValid, faction) ? native<int>(N::FactionLawful, faction) : -1;
        };
        log(path, "Law: replica faction %d (lawful to attack %d), player faction %d (lawful to attack %d)",
            replicaFaction, lawful(replicaFaction), playerFaction, lawful(playerFaction));
        if (lawDump_ && lawLogs_ == 1) {
            char list[300]{};
            std::size_t used = 0;
            for (int id = 0; id < 48 && used + 6 < sizeof(list); ++id) {
                if (!native<BOOL>(N::FactionValid, id)) continue;
                const int lawfulToAttack = native<int>(N::FactionLawful, id);
                used += static_cast<std::size_t>(
                    sprintf_s(list + used, sizeof(list) - used, "%d%s ", id, lawfulToAttack ? "*" : ""));
            }
            log(path, "Law: valid factions (* = lawful to attack): %s", list);
        }
    }

    void updateWeapon(u64 now, i16 weapon, bool gold) {
        if (now < nextEquip_) return;
        nextEquip_ = now + 133;
        if (weapon != weapon_) {
            if (weapon_ >= 0) native<void>(N::RemoveWeapon, actor_, int(weapon_));
            weapon_ = weapon;
            gold_ = !gold;
        }
        if (weapon < 0) {
            const int held = native<int>(N::WeaponInHand, actor_);
            if (held >= 0 && held <= 37) native<void>(N::RemoveWeapon, actor_, held);
            return;
        }
        if (!native<BOOL>(N::HasWeapon, actor_, int(weapon)))
            native<void>(N::GiveWeapon, actor_, int(weapon), 1.0f, FALSE, 0);
        if (native<int>(N::WeaponInHand, actor_) != weapon)
            native<void>(N::PutWeaponInHand, actor_, int(weapon), 0);
        if (gold != gold_) {
            native<void>(N::SetGold, actor_, int(weapon), BOOL(gold));
            gold_ = gold;
        }
    }

    void firePendingShot(const std::filesystem::path& path) {
        if (pendingShot_ < 0) return;
        if (!actor_ || !valid(actor_)) return;
        if (native<BOOL>(N::IsDead, actor_)) {
            pendingShot_ = NoWeapon;
            return;
        }
        const int weapon = pendingShot_ >= 0 ? int(pendingShot_) : int(weapon_);
        pendingShot_ = NoWeapon;
        const int category = weaponCategory(weapon);
        if (category < 0) {
            log(path, "Replica shot skipped for weapon %d", weapon);
            return;
        }
        const auto pitch = lastAimPitch_ * Rad;
        const auto yaw = lastAimYaw_ * Rad;
        NativeVector origin({lastAimFrom_.x, lastAimFrom_.y + 1.45f, lastAimFrom_.z});
        NativeVector target({lastAimFrom_.x + std::cos(yaw) * std::cos(pitch) * 40.f,
                             lastAimFrom_.y + 1.45f + std::sin(pitch) * 40.f,
                             lastAimFrom_.z + std::sin(yaw) * std::cos(pitch) * 40.f});
        native<void>(N::FireProjectile, actor_, category, 1.0f, origin.data(), target.data());
        log(path, "Replica fired weapon %d category %d", weapon, category);
    }

    Actor actor_{};
    Actor mountActor_{};
    Blip blip_{};
    Layout layout_{};
    i16 model_{-1}, variation_{-1}, pendingModel_{-1};
    i16 mountModel_{-1}, pendingMountModel_{-1};
    i16 reported_{-1};  // last ped whose clamped variation was logged
    i16 weapon_{NoWeapon};
    bool alternate_{}, aiming_{}, gold_{}, moving_{}, standing_{}, crouched_{}, drawn_{};
    // Intent replication: the task target last issued to the replica, and the
    // gait and phase state it was issued with.
    Vector3 moveTarget_{};
    bool hasTarget_{}, phaseLocked_{};
    int gait_{1};
    float lastSpeed_{};
    float lastHeading_{NAN};
    float mountHeading_{NAN};
    u64 requestAt_{}, retry_{}, nextAim_{}, nextEquip_{}, nextMove_{}, nextPosture_{}, nextDraw_{};
    u64 mountRequestAt_{}, mountRetry_{}, nextMountMove_{}, nextMountAttach_{};
    u64 respawnAt_{}, nextDiag_{}, nextSnapLog_{};
    int lawFaction_{-1}, lawLogs_{};
    bool lawDump_{};
    u16 attachmentRevision_{};
    u16 mountAttachmentRevision_{};
    bool attachmentKnown_{}, attached_{}, ownsMount_{}, mountMoving_{}, mountStanding_{};
    u16 lastRemoteHealth_{1000};
    bool peerDown_{};
    i16 pendingShot_{NoWeapon};
    float lastAimYaw_{}, lastAimPitch_{};
    Vector3 lastAimFrom_{};
};

class DoorSynchronizer {
public:
    void reset() {
        observations_.clear();
        suppressions_.clear();
        nextScan_ = 0;
    }

    void apply(u64 now, UdpSession& network) {
        for (const auto& delta : network.takeDoors()) {
            NativeVector probe({delta.probe[0], delta.probe[1], delta.probe[2]});
            const int door = native<int>(N::FindNearestDoor, probe.data(), 4.5f);
            if (!door || !native<BOOL>(N::DoorValid, door)) continue;
            const bool locked = native<BOOL>(N::DoorLocked, door) != FALSE;
            const bool open = native<BOOL>(N::DoorOpened, door) != FALSE ||
                              native<BOOL>(N::DoorOpening, door) != FALSE;
            if (locked != delta.locked) native<void>(N::SetDoorLock, door, int(delta.locked));
            if (open != delta.open) {
                if (delta.open) {
                    native<void>(N::OpenDoorDirection, door, 1);
                    native<int>(N::SetDoorCurrentSpeed, door, 2.f, 2.f);
                } else {
                    native<void>(N::CloseDoor, door, 2.f);
                }
                suppressions_.push_back({door, delta.locked, delta.open, now + 2500});
            }
            if (locked != delta.locked && open == delta.open)
                suppressions_.push_back({door, delta.locked, delta.open, now + 2500});
            updateObservation(door, delta, now);
        }
    }

    void scan(Actor local, u64 now, UdpSession& network) {
        if (!local || !valid(local) || !network.connected() || now < nextScan_) return;
        nextScan_ = now + 350;
        const auto center = position(local);
        if (!finite(center)) return;
        std::vector<int> seen;
        seen.reserve(25);
        for (int x = -2; x <= 2; ++x) {
            for (int z = -2; z <= 2; ++z) {
                const Vector3 point{center.x + float(x) * 3.5f, center.y,
                                    center.z + float(z) * 3.5f};
                NativeVector probe(point);
                const int door = native<int>(N::FindNearestDoor, probe.data(), 3.2f);
                if (!door || !native<BOOL>(N::DoorValid, door) ||
                    std::find(seen.begin(), seen.end(), door) != seen.end()) continue;
                seen.push_back(door);
                const bool locked = native<BOOL>(N::DoorLocked, door) != FALSE;
                const bool open = native<BOOL>(N::DoorOpened, door) != FALSE ||
                                  native<BOOL>(N::DoorOpening, door) != FALSE;
                auto found = std::find_if(observations_.begin(), observations_.end(),
                    [door](const Observation& observation) { return observation.handle == door; });
                if (found == observations_.end()) {
                    observations_.push_back({door, DoorDelta{0, {point.x, point.y, point.z},
                                                              locked, open}, now});
                    if (locked || open) {
                        DoorDelta delta{0, {point.x, point.y, point.z}, locked, open};
                        network.queueDoor(delta);
                    }
                    continue;
                }
                found->lastSeen = now;
                if (suppressLocalEcho(door, locked, open, now)) {
                    found->state.locked = locked;
                    found->state.open = open;
                    continue;
                }
                if (found->state.locked != locked || found->state.open != open) {
                    DoorDelta delta{0, {point.x, point.y, point.z}, locked, open};
                    if (network.queueDoor(delta)) found->state = delta;
                }
            }
        }
        std::erase_if(observations_, [now](const Observation& observation) {
            return now - observation.lastSeen > 5000;
        });
        std::erase_if(suppressions_, [now](const Suppression& suppression) {
            return now >= suppression.expiresAt;
        });
    }

private:
    struct Observation { int handle; DoorDelta state; u64 lastSeen; };
    struct Suppression { int handle; bool locked, open; u64 expiresAt; };

    bool suppressLocalEcho(int door, bool locked, bool open, u64 now) {
        for (auto it = suppressions_.begin(); it != suppressions_.end();) {
            if (now >= it->expiresAt) {
                it = suppressions_.erase(it);
                continue;
            }
            if (it->handle == door) {
                const bool matches = it->locked == locked && it->open == open;
                if (matches) it = suppressions_.erase(it);
                return true;
            }
            ++it;
        }
        return false;
    }

    void updateObservation(int door, const DoorDelta& state, u64 now) {
        auto found = std::find_if(observations_.begin(), observations_.end(),
            [door](const Observation& observation) { return observation.handle == door; });
        if (found == observations_.end())
            observations_.push_back({door, state, now});
        else {
            found->state = state;
            found->lastSeen = now;
        }
    }

    std::vector<Observation> observations_;
    std::vector<Suppression> suppressions_;
    u64 nextScan_{};
};

std::optional<Pose> capturePose(Actor actor, Entity id) {
    if (!actor || !valid(actor)) return {};
    Pose pose{};
    const auto p = position(actor);
    if (!finite(p) || !quantizePosition({p.x, p.y, p.z}, pose.cell, pose.positionCm)) return {};
    const auto heading = native<float>(N::Heading, actor);
    if (!std::isfinite(heading)) return {};
    const auto half = std::remainder(heading, 360.f) * Rad * 0.5f;
    const auto rotation = packRotation({0.f, std::sin(half), 0.f, std::cos(half)});
    if (!rotation) return {};
    pose.id = id;
    pose.rotation = *rotation;
    const auto velocity = readVector(N::Velocity, actor);
    if (finite(velocity)) {
        const auto cmPerSecond = [](float v) { return static_cast<i16>(
            std::lround(std::clamp(v * 100.f, -32767.f, 32767.f))); };
        pose.velocityCms = {cmPerSecond(velocity.x), cmPerSecond(velocity.y),
                            cmPerSecond(velocity.z)};
    }
    return pose;
}

class NpcSynchronizer {
public:
    Actor actorFor(Entity id) const {
        if (!id) return 0;
        const auto found = replicas_.find(id);
        return found != replicas_.end() && valid(found->second.actor) ? found->second.actor : 0;
    }

    void reset() {
        for (auto& [id, npc] : replicas_) {
            (void)id;
            clearActor(npc);
        }
        replicas_.clear();
        if (layout_ && native<BOOL>(N::ObjectValid, layout_))
            native<void>(N::DestroyLayout, layout_);
        layout_ = 0;
        nextScan_ = 0;
        nextCleanup_ = 0;
        if (ambientSuppressed_) {
            native<void>(N::EnableAmbientSpawning, TRUE);
            ambientSuppressed_ = false;
        }
    }

    void update(bool enabled, Actor local, Actor remotePlayer, Actor remoteMount,
                u64 now, UdpSession& network, const std::filesystem::path& path) {
        if (!enabled) {
            if (ambientSuppressed_) {
                native<void>(N::EnableAmbientSpawning, TRUE);
                ambientSuppressed_ = false;
            }
            network.takeNpcs();
            return;
        }
        for (const auto& received : network.takeNpcs()) {
            const auto& sample = received.sample;
            auto& npc = replicas_[sample.id];
            if (npc.model != sample.model || npc.variation != sample.variation) {
                clearActor(npc);
                npc.history.clear();
                npc.killed = false;
                npc.model = sample.model;
                npc.variation = sample.variation;
            }
            if (!npc.history.push(static_cast<double>(received.receivedAt),
                                  sample.pose, sample.model)) continue;
            npc.lastReceived = received.receivedAt;
            npc.health = sample.healthPermille;
            npc.dead = (sample.flags & NpcDead) != 0;
        }

        if (!network.connected() || network.worldAuthority()) {
            if (ambientSuppressed_) {
                native<void>(N::EnableAmbientSpawning, TRUE);
                ambientSuppressed_ = false;
            }
            if (network.worldAuthority()) {
                for (const auto& hit : network.takeNpcHits()) {
                    const Actor target = static_cast<Actor>(hit.npcId);
                    if (!target || target == local || !valid(target) ||
                        native<BOOL>(N::IsPlayer, target))
                        continue;
                    setActorHealthPermille(target, hit.healthPermille, true);
                    if ((hit.flags & NpcDead) != 0 && !native<BOOL>(N::IsDead, target))
                        native<void>(N::KillActor, target);
                }
                publish(local, now, network);
            } else {
                network.takeNpcHits();
            }
            return;
        }
        network.takeNpcHits();

        suppressGuestAmbient(local, remotePlayer, remoteMount, now);

        for (auto it = replicas_.begin(); it != replicas_.end();) {
            auto& npc = it->second;
            if (!npc.lastReceived || now < npc.lastReceived ||
                now - npc.lastReceived > 1800) {
                clearActor(npc);
                it = replicas_.erase(it);
                continue;
            }
            const double renderAt = now > 50 ? double(now - 50) : 0.0;
            const auto pose = npc.history.sample(renderAt, 250.0);
            if (pose && ensureActor(it->first, npc, *pose, local, now, path))
                moveActor(it->first, npc, *pose, now, network);
            ++it;
        }
    }

private:
    struct ReplicaNpc {
        MotionHistory history;
        Actor actor{};
        i16 model{-1}, variation{-1}, pendingModel{-1};
        u16 health{1000}, appliedHealth{0xffff};
        u64 lastReceived{}, requestAt{}, retryAt{}, nextMove{}, nextAiControl{};
        float heading{NAN};
        bool dead{}, killed{}, moving{}, standing{true};
    };

    void publish(Actor local, u64 now, UdpSession& network) {
        if (!local || !valid(local) || now < nextScan_) return;
        nextScan_ = now + NpcSendIntervalMs;
        const auto center = position(local);
        if (!finite(center)) return;
        std::array<int, 256> handles{};
        const auto found = worldGetAllActors(handles.data(), static_cast<int>(handles.size()));
        const auto count = std::clamp(found, 0, static_cast<int>(handles.size()));
        std::vector<std::pair<float, NpcSnapshot>> nearby;
        nearby.reserve(24);
        for (int i = 0; i < count; ++i) {
            const Actor actor = handles[static_cast<std::size_t>(i)];
            if (!actor || actor == local || !valid(actor) || native<BOOL>(N::IsPlayer, actor))
                continue;
            const int model = native<int>(N::ActorEnum, actor);
            if (playerStoryModel(model)) continue;
            const auto point = position(actor);
            if (!finite(point)) continue;
            const float distance = distanceSquared(point, center);
            if (distance > 55.f * 55.f) continue;
            NpcSnapshot sample{};
            sample.id = static_cast<Entity>(actor);
            sample.model = static_cast<i16>(model);
            if (!knownModel(sample.model)) continue;
            sample.variation = static_cast<i16>(
                std::clamp(outfit(actor, sample.model), 0, 63));
            const auto health = actorHealthPermille(actor);
            const auto pose = capturePose(actor, sample.id);
            if (!health || !pose) continue;
            sample.healthPermille = *health;
            sample.pose = *pose;
            if (native<BOOL>(N::IsDead, actor)) sample.flags |= NpcDead;
            nearby.emplace_back(distance, sample);
        }
        std::sort(nearby.begin(), nearby.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        std::array<NpcSnapshot, 24> samples{};
        const auto countToSend = std::min(samples.size(), nearby.size());
        for (std::size_t i = 0; i < countToSend; ++i) samples[i] = nearby[i].second;
        network.submitNpcs({samples.data(), countToSend});
    }

    bool ensureActor(Entity id, ReplicaNpc& npc, const RenderPose& pose, Actor local,
                     u64 now, const std::filesystem::path& path) {
        if (npc.actor && (!valid(npc.actor) || npc.actor == local ||
                          native<BOOL>(N::IsPlayer, npc.actor))) {
            clearActor(npc);
        }
        if (npc.actor) return true;
        const auto model = static_cast<i16>(pose.model);
        if (!knownModel(model)) return false;
        if (npc.pendingModel != model) {
            npc.pendingModel = model;
            npc.requestAt = now;
            npc.retryAt = 0;
            native<void>(N::RequestActor, int(model), TRUE, FALSE);
        }
        if (now < npc.retryAt) return false;
        if (!native<BOOL>(N::ActorLoaded, int(model), 0)) {
            if (now - npc.requestAt >= StreamTimeout) {
                npc.requestAt = now;
                npc.retryAt = now + 1000;
                native<void>(N::RequestActor, int(model), TRUE, FALSE);
            }
            return false;
        }
        if (!layout_ || !native<BOOL>(N::ObjectValid, layout_)) {
            layout_ = native<Layout>(N::CreateLayout, "RDRCoopNpcLayout");
            if (!layout_) {
                npc.retryAt = now + 1000;
                log(path, "CREATE_LAYOUT failed while spawning replicated NPC");
                return false;
            }
        }
        const Vector3 dst{pose.position[0], pose.position[1], pose.position[2]};
        const float heading = 2.f * std::atan2(pose.rotation[1], pose.rotation[3]) / Rad;
        const auto name = "RDRCoopNpc" + std::to_string(id);
        const auto actor = native<Actor>(N::CreateActor, layout_, name.c_str(), int(model),
            Vector2{dst.x, dst.y}, dst.z, Vector2{0.f, heading}, 0.f);
        if (!valid(actor) || actor == local || native<BOOL>(N::IsPlayer, actor)) {
            npc.retryAt = now + 1000;
            return false;
        }
        npc.actor = actor;
        native<void>(N::SetVariation, actor, int(npc.variation));
        native<void>(N::Invulnerable, actor, FALSE);
        native<void>(N::AllowBump, actor, TRUE);
        native<void>(N::CanBump, actor, TRUE);
        native<void>(N::SetDrawActor, actor, TRUE);
        suppressAi(actor, true);
        native<void>(N::TaskStandStill, actor, -1.f, 0, 0);
        npc.standing = true;
        npc.moving = false;
        npc.heading = NAN;
        npc.appliedHealth = 0xffff;
        npc.killed = false;
        npc.nextMove = now;
        return true;
    }

    void moveActor(Entity id, ReplicaNpc& npc, const RenderPose& pose, u64 now, UdpSession& network) {
        if (!npc.actor || !valid(npc.actor)) return;
        if (npc.killed && !npc.dead) {
            clearActor(npc);
            npc.killed = false;
            npc.requestAt = 0;
            return;
        }
        if (npc.dead) {
            if (!npc.killed) {
                setActorHealthPermille(npc.actor, 0, false);
                native<void>(N::KillActor, npc.actor);
                npc.killed = true;
            }
            return;
        }
        const bool localDead = native<BOOL>(N::IsDead, npc.actor) != FALSE;
        const auto localHealth = actorHealthPermille(npc.actor);
        if (localDead) {
            if (!npc.killed) {
                network.queueNpcHit(id, 0, true);
                npc.killed = true;
                npc.appliedHealth = 0;
            }
            return;
        }
        if (localHealth && npc.appliedHealth != 0xffff && *localHealth < npc.appliedHealth) {
            network.queueNpcHit(id, *localHealth, false);
            npc.appliedHealth = *localHealth;
        } else if (npc.health != npc.appliedHealth &&
                   (npc.appliedHealth == 0xffff || npc.health < npc.appliedHealth)) {
            setActorHealthPermille(npc.actor, npc.health, false);
            npc.appliedHealth = npc.health;
        }

        if (now >= npc.nextAiControl) {
            suppressAi(npc.actor);
            npc.nextAiControl = now + 1000;
        }
        const Vector3 target{pose.position[0], pose.position[1], pose.position[2]};
        const auto actual = position(npc.actor);
        if (!finite(target) || !finite(actual)) return;
        const float errorSquared = distanceSquared(actual, target);
        const float errorDist = std::sqrt(errorSquared);
        const bool snapped = errorSquared > 9.f * 9.f;
        if (snapped) {
            native<void>(N::ClearTask, npc.actor);
            NativeVector destination(target);
            native<void>(N::Teleport, npc.actor, destination.data(), FALSE, FALSE, FALSE);
            npc.standing = false;
            npc.moving = false;
            npc.nextMove = now;
        }
        const float vx = pose.velocity[0], vz = pose.velocity[2];
        const float speed = std::hypot(vx, vz);
        const bool moving = speed > 0.25f || errorDist > 0.6f;
        if (moving && (!npc.moving || now >= npc.nextMove)) {
            if (npc.standing) native<void>(N::ClearTask, npc.actor);
            const Vector3 lead{target.x + vx * 0.35f, target.y, target.z + vz * 0.35f};
            const float desired = std::clamp(speed + (errorDist > 0.6f ? errorDist * 1.2f : 0.f),
                                             0.6f, 9.5f);
            const int gait = desired > 3.8f ? 3 : desired > 1.65f ? 2 : 1;
            NativeVector destination(lead);
            native<void>(N::MoveTo, npc.actor, destination.data(), gait);
            native<void>(N::OverrideSpeed, npc.actor, desired);
            npc.nextMove = now + 150;
            npc.standing = false;
        } else if (!moving && !npc.standing) {
            native<void>(N::TaskStandStill, npc.actor, -1.f, 0, 0);
            npc.standing = true;
        }
        npc.moving = moving;
        const float heading = 2.f * std::atan2(pose.rotation[1], pose.rotation[3]) / Rad;
        if (!std::isfinite(npc.heading) ||
            std::abs(std::remainder(heading - npc.heading, 360.f)) > (moving ? 20.f : 1.f)) {
            native<void>(N::SetHeading, npc.actor, heading, FALSE);
            npc.heading = heading;
        }
    }

    void suppressAi(Actor actor, bool clearTask = false) {
        if (clearTask) native<void>(N::ClearTask, actor);
        native<void>(N::DisablePerception, actor);
        native<void>(N::SetWeaponReactions, actor, FALSE);
        native<void>(N::SetWeaponReactionFlee, actor, FALSE);
    }

    void clearActor(ReplicaNpc& npc) {
        if (npc.actor && !native<BOOL>(N::IsPlayer, npc.actor))
            native<void>(N::DestroyActor, npc.actor);
        npc.actor = 0;
        npc.moving = false;
        npc.standing = true;
        npc.heading = NAN;
        npc.appliedHealth = 0xffff;
        npc.killed = false;
    }

    bool ownsActor(Actor actor) const {
        for (const auto& [id, npc] : replicas_) {
            (void)id;
            if (npc.actor == actor) return true;
        }
        return false;
    }

    void suppressGuestAmbient(Actor local, Actor remotePlayer, Actor remoteMount, u64 now) {
        if (!ambientSuppressed_) {
            native<void>(N::EnableAmbientSpawning, FALSE);
            native<int>(N::DestroyAmbientActors);
            ambientSuppressed_ = true;
        }
        if (!local || !valid(local) || now < nextCleanup_) return;
        nextCleanup_ = now + 250;
        const auto center = position(local);
        if (!finite(center)) return;
        const Actor localMount = native<Actor>(N::GetActorsHorse, local);
        std::array<int, 256> handles{};
        const auto found = worldGetAllActors(handles.data(), static_cast<int>(handles.size()));
        const auto count = std::clamp(found, 0, static_cast<int>(handles.size()));
        for (int i = 0; i < count; ++i) {
            const Actor actor = handles[static_cast<std::size_t>(i)];
            if (!actor || !valid(actor) || actor == local || actor == localMount ||
                actor == remotePlayer || actor == remoteMount ||
                native<BOOL>(N::IsPlayer, actor) || native<BOOL>(N::IsHorse, actor) ||
                ownsActor(actor))
                continue;
            const auto point = position(actor);
            if (!finite(point) || distanceSquared(point, center) > 85.f * 85.f) continue;
            native<void>(N::DestroyActor, actor);
        }
    }

    std::unordered_map<Entity, ReplicaNpc> replicas_;
    Layout layout_{};
    u64 nextScan_{};
    u64 nextCleanup_{};
    bool ambientSuppressed_{};
};

class PropSynchronizer {
public:
    void reset() {
        for (auto& [id, prop] : replicas_) {
            (void)id;
            setPosition(prop.object, prop.localPosition);
            setOrientation(prop.object, prop.localOrientation);
        }
        replicas_.clear();
        sources_.clear();
        if (layout_ && native<BOOL>(N::ObjectValid, layout_))
            native<void>(N::DestroyLayout, layout_);
        layout_ = 0;
        nextScan_ = 0;
    }

    void update(bool enabled, Actor local, u64 now, UdpSession& network) {
        const auto generation = network.generation();
        if (generation_ && generation != generation_) reset();
        generation_ = generation;
        if (!enabled) {
            if (!replicas_.empty()) reset();
            network.takeProps();
            return;
        }
        if (network.worldAuthority()) {
            publish(local, now, network);
            return;
        }
        const bool hasCenter = local && valid(local);
        const auto center = hasCenter ? position(local) : Vector3{};
        for (const auto& received : network.takeProps()) {
            const auto& sample = received.sample;
            if (hasCenter && finite(center) &&
                distanceSquared(center, nativeVector(sample.position)) > 120.f * 120.f)
                continue;
            auto found = replicas_.find(sample.id);
            if (found != replicas_.end() && !native<BOOL>(N::ObjectValid, found->second.object)) {
                replicas_.erase(found);
                found = replicas_.end();
            }
            if (found == replicas_.end()) {
                int object = findObject(sample.origin, sample.model);
                if (!object) object = findObject(sample.position, sample.model);
                if (!object) continue;
                PropReplica replica{};
                replica.object = object;
                replica.localPosition = vector(readVector(N::GetObjectPosition, object));
                replica.localOrientation = vector(readVector(N::GetObjectOrientation, object));
                replica.startPosition = replica.localPosition;
                replica.startOrientation = replica.localOrientation;
                found = replicas_.emplace(sample.id, replica).first;
            }
            auto& replica = found->second;
            const auto current = vector(readVector(N::GetObjectPosition, replica.object));
            const auto currentOrientation =
                vector(readVector(N::GetObjectOrientation, replica.object));
            replica.startPosition = current;
            replica.startOrientation = currentOrientation;
            replica.targetPosition = (sample.flags & 1u) ? sample.position : sample.origin;
            replica.targetOrientation = sample.orientation;
            replica.targetVelocity = (sample.flags & 1u) ? sample.velocity : Vec{};
            replica.startedAt = received.receivedAt;
            replica.blending = true;
            replica.hold = (sample.flags & 1u) != 0;
        }

        for (auto it = replicas_.begin(); it != replicas_.end();) {
            auto& replica = it->second;
            if (!native<BOOL>(N::ObjectValid, replica.object)) {
                it = replicas_.erase(it);
                continue;
            }
            if (!replica.hold && !replica.blending) {
                ++it;
                continue;
            }
            const double elapsed = now > replica.startedAt ? double(now - replica.startedAt) : 0.0;
            const float amount = static_cast<float>(std::clamp(
                elapsed / PropSendIntervalMs, 0.0, 1.0));
            Vec position{}, orientation{};
            for (std::size_t axis = 0; axis < 3; ++axis) {
                position[axis] = std::lerp(replica.startPosition[axis],
                                            replica.targetPosition[axis], amount);
                const float delta = std::remainder(replica.targetOrientation[axis] -
                                                    replica.startOrientation[axis], 360.f);
                orientation[axis] = replica.startOrientation[axis] + delta * amount;
            }
            setPosition(replica.object, position);
            setOrientation(replica.object, orientation);
            setVelocity(replica.object, replica.hold ? replica.targetVelocity : Vec{});
            if (amount >= 1.f && !replica.hold) replica.blending = false;
            ++it;
        }
    }

private:
    struct Query {
        int volume{}, objectSet{};
        ~Query() {
            if (volume && native<BOOL>(N::IsVolumeValid, volume))
                native<void>(N::DestroyVolume, volume);
            if (objectSet && native<BOOL>(N::IsObjectSetValid, objectSet))
                native<void>(N::DestroyObjectSet, objectSet);
        }
        Query() = default;
        Query(const Query&) = delete;
        Query& operator=(const Query&) = delete;
    };
    struct SourceProp {
        std::array<char, PropModelNameBytes> model{};
        Vec origin{}, originalOrientation{};
        u64 lastSeen{}, restoreUntil{};
        bool moved{};
    };
    struct PropReplica {
        int object{};
        Vec localPosition{}, localOrientation{};
        Vec startPosition{}, startOrientation{};
        Vec targetPosition{}, targetOrientation{}, targetVelocity{};
        u64 startedAt{};
        bool blending{}, hold{};
    };

    static Vec vector(Vector3 value) { return {value.x, value.y, value.z}; }
    static Vector3 nativeVector(const Vec& value) { return {value[0], value[1], value[2]}; }

    static void setPosition(int object, const Vec& position) {
        if (object && native<BOOL>(N::ObjectValid, object))
            native<int>(N::SetObjectPosition, object, Vector2{position[0], position[1]},
                        position[2]);
    }

    static void setOrientation(int object, const Vec& orientation) {
        if (object && native<BOOL>(N::ObjectValid, object))
            native<int>(N::SetObjectOrientation, object, Vector2{orientation[0], orientation[1]},
                        orientation[2]);
    }

    static void setVelocity(int object, const Vec& velocity) {
        if (object && native<BOOL>(N::ObjectValid, object)) {
            NativeVector v({velocity[0], velocity[1], velocity[2]});
            native<int>(N::SetPropVelocity, object, v.data());
        }
    }

    bool ensureLayout() {
        if (layout_ && native<BOOL>(N::ObjectValid, layout_)) return true;
        layout_ = native<Layout>(N::CreateLayout, "RDRCoopPropSyncLayout");
        return layout_ != 0;
    }

    bool openQuery(Query& query, const Vec& center, const Vec& extents) {
        if (!ensureLayout()) return false;
        const auto shape = std::bit_cast<float>(u32{2});
        query.volume = native<int>(N::CreateVolumeInLayout, layout_, "RDRCoopPropVolume",
            shape, center[0], center[1], center[2], 0.f, 0.f, 0.f,
            extents[0], extents[1], extents[2]);
        if (!query.volume || !native<BOOL>(N::IsVolumeValid, query.volume)) return false;
        query.objectSet = native<int>(N::CreateObjectSet, "RDRCoopPropSet", layout_, -1, TRUE);
        if (!query.objectSet || !native<BOOL>(N::IsObjectSetValid, query.objectSet)) return false;
        native<int>(N::LocatePhysInsts, query.objectSet, query.volume, "", 1);
        return true;
    }

    static bool modelName(int object, std::array<char, PropModelNameBytes>& output) {
        const char* name = native<const char*>(N::GetObjectModelName, object);
        if (!name || !name[0]) return false;
        std::size_t length{};
        while (length < output.size() && name[length]) ++length;
        if (!length || length == output.size()) return false;
        output.fill(0);
        std::copy_n(name, length, output.begin());
        return true;
    }

    bool objectInUse(int object) const {
        for (const auto& [id, replica] : replicas_) {
            (void)id;
            if (replica.object == object) return true;
        }
        return false;
    }

    int findObject(const Vec& origin, const std::array<char, PropModelNameBytes>& model) {
        Query query;
        if (!openQuery(query, origin, {6.f, 6.f, 6.f})) return 0;
        const int count = std::clamp(native<int>(N::GetObjectSetSize, query.objectSet), 0, 512);
        const auto target = nativeVector(origin);
        int bestObject = 0;
        float bestDistance = 4.5f * 4.5f;
        for (int i = 0; i < count; ++i) {
            const int object = native<int>(N::GetIndexedObjectInObjectSet, i, query.objectSet);
            if (!object || !native<BOOL>(N::ObjectValid, object) || objectInUse(object)) continue;
            std::array<char, PropModelNameBytes> objectModel{};
            if (!modelName(object, objectModel) || objectModel != model) continue;
            const auto point = readVector(N::GetObjectPosition, object);
            if (!finite(point)) continue;
            const float distSq = distanceSquared(point, target);
            if (distSq < bestDistance) {
                bestDistance = distSq;
                bestObject = object;
            }
        }
        return bestObject;
    }

    void publish(Actor local, u64 now, UdpSession& network) {
        if (!local || !valid(local) || now < nextScan_) return;
        nextScan_ = now + PropSendIntervalMs;
        const auto center = position(local);
        if (!finite(center)) return;
        Query query;
        const Vec centerVec = vector(center);
        if (!openQuery(query, centerVec, {55.f, 20.f, 55.f})) return;
        const int count = std::clamp(native<int>(N::GetObjectSetSize, query.objectSet), 0, 512);
        std::vector<std::pair<float, PropSnapshot>> nearby;
        nearby.reserve(24);
        for (int i = 0; i < count; ++i) {
            const int object = native<int>(N::GetIndexedObjectInObjectSet, i, query.objectSet);
            if (!object || !native<BOOL>(N::ObjectValid, object)) continue;
            std::array<char, PropModelNameBytes> model{};
            if (!modelName(object, model)) continue;
            const auto point = readVector(N::GetObjectPosition, object);
            const auto rotation = readVector(N::GetObjectOrientation, object);
            if (!finite(point) || !finite(rotation)) continue;
            const auto current = vector(point);
            const auto currentOrientation = vector(rotation);
            const float distance = distanceSquared(point, center);
            const Entity id = static_cast<Entity>(object);
            auto [entry, inserted] = sources_.try_emplace(id);
            auto& source = entry->second;
            if (inserted || source.model != model) {
                source = SourceProp{model, current, currentOrientation, now, 0, false};
                continue;
            }
            source.lastSeen = now;
            const bool positionChanged =
                distanceSquared(point, nativeVector(source.origin)) > 0.0625f;
            bool orientationChanged{};
            for (std::size_t axis = 0; axis < 3; ++axis)
                orientationChanged |= std::abs(std::remainder(
                    currentOrientation[axis] - source.originalOrientation[axis], 360.f)) > 3.f;
            const bool moved = positionChanged || orientationChanged;
            if (!moved && !source.moved && now >= source.restoreUntil) continue;
            PropSnapshot sample{};
            sample.id = id;
            sample.model = source.model;
            sample.origin = source.origin;
            sample.position = moved ? current : source.origin;
            sample.orientation = moved ? currentOrientation : source.originalOrientation;
            if (moved) {
                const auto vel = readVector(N::GetPropVelocity, object);
                if (finite(vel)) sample.velocity = vector(vel);
                sample.flags = 1;
                source.moved = true;
                source.restoreUntil = 0;
            } else {
                source.moved = false;
                if (!source.restoreUntil) source.restoreUntil = now + 2000;
            }
            nearby.emplace_back(distance, sample);
        }
        std::erase_if(sources_, [now](const auto& entry) {
            return now - entry.second.lastSeen > 10000;
        });
        std::sort(nearby.begin(), nearby.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        std::array<PropSnapshot, 24> samples{};
        const auto countToSend = std::min(samples.size(), nearby.size());
        for (std::size_t i = 0; i < countToSend; ++i) samples[i] = nearby[i].second;
        network.submitProps({samples.data(), countToSend});
    }

    std::unordered_map<Entity, SourceProp> sources_;
    std::unordered_map<Entity, PropReplica> replicas_;
    Layout layout_{};
    u64 nextScan_{};
    u64 nextMissLog_{};
    u32 generation_{};
};

struct LocalAttachment {
    Actor mount{};
    i16 model{NoMount};
    u16 revision{};
    bool mounted{};
    bool called{};
};

std::optional<Sample> capture(Actor actor, Mode mode, LocalAttachment& attachment,
                             bool whistling = false) {
    if (!actor || !valid(actor)) return {};
    const auto entity = mode == Mode::Host ? 1u : 2u;
    const auto pose = capturePose(actor, entity);
    if (!pose) return {};
    Sample sample{};
    sample.pose = *pose;
    // Ped variation sync: the exact model and variation the peer is playing is
    // on the wire, so the replica is not limited to the picker's short list.
    sample.model = static_cast<i16>(native<int>(N::ActorEnum, actor));
    if (!knownModel(sample.model)) return {};
    sample.variation = static_cast<i16>(std::clamp(outfit(actor, sample.model), 0, 63));
    if (native<BOOL>(N::IsCrouching, actor)) sample.activity |= Crouched;
    if (native<BOOL>(N::IsWeaponDrawn, actor)) sample.activity |= Drawn;
    if (native<BOOL>(N::IsJumping, actor)) sample.activity |= Jumping;
    if (!native<BOOL>(N::IsOnGround, actor)) sample.activity |= Airborne;

    const auto planar = std::hypot(sample.pose.velocityCms[0], sample.pose.velocityCms[2]) * 0.01f;
    if (planar > 3.8f) sample.activity |= Sprinting;

    const auto owned = native<Actor>(N::GetActorsHorse, actor);
    const bool riding = native<BOOL>(N::IsRiding, actor) != FALSE;
    const auto ridden = riding ? native<Actor>(N::GetMount, actor) : 0;
    // GET_ACTORS_HORSE is John's assigned horse. A stolen mount is GET_MOUNT.
    const auto mount = horseAlive(ridden) ? ridden : owned;
    const bool follow = horseAlive(owned) && native<BOOL>(N::HorseFollow, 0, owned);
    if (attachment.mount && attachment.mount != mount) attachment.called = false;
    if (riding || whistling || follow) attachment.called = true;
    if (!horseAlive(mount)) attachment.called = false;
    // John's war horse stays hidden until whistle, follow, or a stolen mount.
    // After that, keep the same horse while it remains within 70 m.
    const bool called = horseAlive(mount) && (riding || whistling || follow ||
        (attachment.called &&
         distanceSquared(position(actor), position(mount)) <= 70.f * 70.f));
    if (called) {
        const auto mountModel = static_cast<i16>(native<int>(N::ActorEnum, mount));
        // An unreadable horse enum must not drop the rider's own snapshot.
        if (!knownModel(mountModel)) {
            attachment.mounted = false;
            attachment.mount = 0;
            attachment.model = NoMount;
            attachment.called = false;
        } else {
            if (!attachment.mounted || attachment.mount != mount || attachment.model != mountModel) {
                if (++attachment.revision == 0) ++attachment.revision;
            }
            attachment.mounted = riding;
            attachment.mount = mount;
            attachment.model = mountModel;
            const auto mountPose = capturePose(mount, entity);
            if (!mountPose) {
                attachment.mounted = false;
                attachment.mount = 0;
                attachment.model = NoMount;
            } else {
                sample.mountModel = mountModel;
                sample.mountId = static_cast<Entity>(mount);
                sample.mountPose = *mountPose;
                if (riding) {
                    sample.activity |= Mounted;
                    sample.pose.attachmentRevision = attachment.revision;
                    sample.mountPose.attachmentRevision = attachment.revision;
                } else {
                    sample.activity |= HorsePresent;
                    sample.pose.attachmentRevision = 0;
                    sample.mountPose.attachmentRevision = 0;
                }
            }
        }
    } else {
        attachment.mounted = false;
        attachment.mount = 0;
        attachment.model = NoMount;
        attachment.called = false;
    }
    const auto weapon = native<int>(N::WeaponInHand, actor);
    if (weapon >= 0 && weapon <= 37 && knownWeapon(static_cast<i16>(weapon))) {
        sample.weapon = static_cast<i16>(weapon);
        if (native<BOOL>(N::IsGold, actor, weapon)) sample.pose.flags |= GoldWeapon;
    }
    if (native<BOOL>(N::IsFrozen, actor)) sample.pose.flags |= Frozen;
    const auto camera = native<Cam>(N::Camera);
    const auto mouse = native<BOOL>(N::UsingMouse);
    const auto pad = mouse ? -1 : native<int>(N::PadIndex, actor);
    if ((mouse && native<BOOL>(N::RightMouse)) ||
        (pad >= 0 && native<BOOL>(N::ButtonDown, pad, 0, 0, 0))) sample.pose.flags |= Aiming;
    if (camera) {
        const auto direction = cameraForward(camera);
        if (finite(direction)) {
            const auto pitch = std::atan2(direction.y, std::hypot(direction.x, direction.z)) / Rad;
            const auto yaw = std::atan2(direction.z, direction.x) / Rad;
            sample.pose.aimYaw = static_cast<i16>(std::lround(std::clamp(yaw, -180.f, 180.f) * 100.f));
            sample.pose.aimPitch = static_cast<i16>(std::lround(std::clamp(pitch, -90.f, 90.f) * 100.f));
        }
    }
    return sample;
}

// ---- Name tag -------------------------------------------------------------
// Projection helpers used to cross-check the game's own world-to-screen native
// (0xBB3CDF72) with a plain pinhole model built from the game camera.
Vector3 tdSub(Vector3 a, Vector3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float tdDot(Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vector3 tdScale(Vector3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
Vector3 tdCross(Vector3 a, Vector3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vector3 tdUnit(Vector3 a) {
    const auto length = std::sqrt(tdDot(a, a));
    return length > 1e-6f ? tdScale(a, 1.f / length) : Vector3{0.f, 0.f, 0.f};
}

// Pinhole projection to the 0..1 screen space used by drawRect/drawText.
// rightIsForwardCrossUp picks the handedness (unknown for this engine, so the
// debug build draws both and the video shows which one lands on the actor).
bool tdPinhole(Vector3 world, Vector3 origin, Vector3 forward, Vector3 upHint,
               float verticalFovDegrees, float aspect, bool rightIsForwardCrossUp,
               float& screenX, float& screenY) {
    const auto f = tdUnit(forward);
    const auto up = tdUnit(tdSub(upHint, tdScale(f, tdDot(upHint, f))));
    if (tdDot(f, f) < 0.5f || tdDot(up, up) < 0.5f) return false;
    const auto right = rightIsForwardCrossUp ? tdUnit(tdCross(f, up)) : tdUnit(tdCross(up, f));
    const auto d = tdSub(world, origin);
    const auto depth = tdDot(d, f);
    if (!(depth > 0.05f)) return false;
    const auto tanV = std::tan(verticalFovDegrees * 0.5f * Rad);
    if (!(tanV > 0.f) || !(aspect > 0.f)) return false;
    screenX = 0.5f + 0.5f * (tdDot(d, right) / depth) / (tanV * aspect);
    screenY = 0.5f - 0.5f * (tdDot(d, up) / depth) / tanV;
    return std::isfinite(screenX) && std::isfinite(screenY);
}

void nameTag(Actor actor, const char* text, const std::filesystem::path& logPath, Actor local) {
    if (!valid(actor)) return;
    const auto base = position(actor);
    auto head = base;
    head.y += 1.95f;
    const auto cam = native<Cam>(N::Camera);
    if (!cam || !finite(head) || !finite(base)) return;
    const auto origin = readVector(N::CameraPosition, cam);
    const auto forward = cameraForward(cam);
    const auto dot = (head.x - origin.x) * forward.x + (head.y - origin.y) * forward.y +
                     (head.z - origin.z) * forward.z;
    float x = NAN, y = NAN;
    NativeVector point(head);
    native<void>(N::Project, point.data(), &x, &y);
    // For a point in front of the camera the native returns the usual 0..1 screen
    // position (x right, y down), the same space drawRect/drawText use. For a point
    // behind the camera it returns a mirrored position, which is why the dot check
    // below must use the real forward vector (see cameraForward).

    int reason = 0;  // 0 = drawn, 1 = behind camera, 2 = invalid projection, 3 = off screen
    if (!std::isfinite(dot) || dot <= 0.f) reason = 1;
    else if (!std::isfinite(x) || !std::isfinite(y)) reason = 2;
    else if (x < 0.f || x > 1.f || y < 0.025f || y > 1.f) reason = 3;

    if (reason != 0) return;
    x = std::clamp(x, 0.041f, 0.959f);
    y = std::min(y, 0.979f);
    drawRect(x, y, 0.078f, 0.035f, 18, 19, 21, 184, 0.12f);
    drawText(x, y - 0.013f, text, 255, 246, 224, 255, Droid, NameTagSize, Center);
}

// Campaign groundwork, log only: records when the game's mission machinery changes state, so the
// "mission started / passed / failed" signals can be read from RDRCoop.log. Script names are
// polled with _IS_ANY_NAMED_SCRIPT_RUNNING. The built-in list comes from the PC scripts named in
// recon/verified_sync_natives.md; [Probe] Scripts=a,b,c in RDRCoop.ini adds more. Nothing here
// changes anything in the game.
// Log-only network health meter. When someone reports "it shows up 30 seconds late", the
// RDRCoop.log of the PC that sees the lag says whether the cause is the connection (gaps,
// growing "queue"), the game itself (fps, frame hitches, idle frames) or the replica.
class NetDiag {
public:
    static constexpr u64 ReportMs = 5000, HitchMs = 400, GapMs = 1000;
    static constexpr int MaxLines = 1500;

    struct Sample {
        u64 now{};
        bool connected{}, canPlay{}, replica{};
        u64 receivedAt{};
        u32 latestTick{}, sentTick{};
    };

    template<class Emit>
    void update(const Sample& s, Emit&& emit) {
        if (!s.connected) {
            reset();
            return;
        }
        if (!windowAt_) windowAt_ = s.now;
        if (lastFrameAt_) {
            const u64 dt = s.now - lastFrameAt_;
            if (dt > maxFrame_) maxFrame_ = dt;
            if (dt > HitchMs && lines_ < MaxLines) {
                ++lines_;
                char line[160]{};
                sprintf_s(line, "Net t=%llu: frame hitch %llu ms", ull(s.now), ull(dt));
                emit(line);
            }
        }
        lastFrameAt_ = s.now;
        ++frames_;
        if (!s.canPlay) ++idleFrames_;
        if (s.replica) ++replicaFrames_;

        if (s.receivedAt && s.receivedAt != lastRx_) {
            const u64 gap = lastRx_ ? s.receivedAt - lastRx_ : 0;
            if (gap > maxRxGap_) maxRxGap_ = gap;
            if (gapOpen_ && lines_ < MaxLines) {
                ++lines_;
                char line[160]{};
                sprintf_s(line, "Net t=%llu: state packets are back after %llu ms", ull(s.now), ull(gap));
                emit(line);
            }
            gapOpen_ = false;
            ++rxBatches_;
            lastRx_ = s.receivedAt;
            const std::int32_t step = static_cast<std::int32_t>(s.latestTick - lastLatest_);
            if (!haveTick_ || step < -1000 || step > 100000) {
                haveTick_ = true;       // first packet, or the peer restarted its tick counter
                baseRecv_ = s.receivedAt;
                tickTotal_ = 0;
                relMin_ = 0;
                rel_ = 0;
            } else {
                if (step > 0) {
                    tickTotal_ += static_cast<std::uint64_t>(step);
                    ticksWindow_ += static_cast<std::uint64_t>(step);
                }
                // Arrival time minus the sender's own clock: it only grows when packets get
                // stuck somewhere (the sender's tick clock is not affected by its frame rate).
                rel_ = (static_cast<std::int64_t>(s.receivedAt) - static_cast<std::int64_t>(baseRecv_)) -
                       static_cast<std::int64_t>(tickTotal_ * StateSendIntervalMs);
                if (rel_ < relMin_) relMin_ = rel_;
            }
            lastLatest_ = s.latestTick;
        } else if (lastRx_ && !gapOpen_ && s.now - lastRx_ > GapMs && lines_ < MaxLines) {
            gapOpen_ = true;
            ++lines_;
            char line[160]{};
            sprintf_s(line, "Net t=%llu: no state packet for more than %llu ms", ull(s.now), ull(GapMs));
            emit(line);
        }

        if (s.now - windowAt_ >= ReportMs && lines_ < MaxLines) {
            ++lines_;
            const double secs = static_cast<double>(s.now - windowAt_) / 1000.0;
            const unsigned idle = frames_ ? static_cast<unsigned>(idleFrames_ * 100 / frames_) : 0u;
            const unsigned withReplica = frames_ ? static_cast<unsigned>(replicaFrames_ * 100 / frames_) : 0u;
            char line[300]{};
            sprintf_s(line,
                "Net t=%llu: fps %.1f frameMax %llums idle %u%% replica %u%% rx %.1f/s rxGapMax %llums "
                "ticks %.1f/s queue %lldms latest %u sent %u",
                ull(s.now), frames_ / secs, ull(maxFrame_), idle, withReplica, rxBatches_ / secs,
                ull(maxRxGap_), ticksWindow_ / secs, static_cast<long long>(rel_ - relMin_),
                s.latestTick, s.sentTick);
            emit(line);
            windowAt_ = s.now;
            frames_ = idleFrames_ = replicaFrames_ = rxBatches_ = 0;
            ticksWindow_ = 0;
            maxFrame_ = maxRxGap_ = 0;
        }
    }

private:
    static unsigned long long ull(u64 v) { return static_cast<unsigned long long>(v); }
    void reset() {
        windowAt_ = lastFrameAt_ = lastRx_ = baseRecv_ = 0;
        frames_ = idleFrames_ = replicaFrames_ = rxBatches_ = 0;
        ticksWindow_ = tickTotal_ = 0;
        maxFrame_ = maxRxGap_ = 0;
        lastLatest_ = 0;
        rel_ = relMin_ = 0;
        haveTick_ = gapOpen_ = false;
    }

    u64 windowAt_{}, lastFrameAt_{}, lastRx_{}, baseRecv_{}, maxFrame_{}, maxRxGap_{};
    std::uint64_t frames_{}, idleFrames_{}, replicaFrames_{}, rxBatches_{}, ticksWindow_{}, tickTotal_{};
    std::int64_t rel_{}, relMin_{};
    u32 lastLatest_{};
    int lines_{};
    bool haveTick_{}, gapOpen_{};
};

class MissionProbe {
public:
    struct Sample {
        u64 now{};
        Actor local{};
        bool dead{}, cutscene{}, controllable{}, faded{}, paused{}, ui{};
        Vector3 pos{};
    };

    static constexpr std::size_t MaxNames = 192, MaxLines = 1500;
    static constexpr u64 PollMs = 250;
    static constexpr float JumpMeters = 40.0f;

    void configure(const char* extra) {
        static constexpr const char* defaults[] = {
            "pause", "pressstart", "pr_end", "twinrocks", "twinrocks_escort", "cochinay_z", "nosalida",
            "tumbleweed", "agaveviejo", "fivefingerfillet", "fivefingerfillet_esc_teleport", "dueling",
            "wrestlebull", "passenger_camp", "train_brain", "event_tes_boss", "doorkick", "rcm_bonnie1",
            "rcm_bonnie2", "rcm_merchant2", "rcm_water3", "rcm_lights4", "campfire04_gringo",
            "campfire05_gringo", "traincarbox01_gringo",
            "armadillo", "armadillo_escort", "ridgewood", "ridgewood_farm", "blackwater",
            "beecher", "macfarlane", "macfarlanes", "gaptooth", "tumbleweed_bounty",
            "fortmercer", "escalera", "chuparall", "tesoro", "nosalida_escort",
            // PC story scripts. The Bonnie race "Obstacles in Our Path" is ranch03.
            "intro01", "ranch01", "ranch02", "ranch03", "ranch04", "ranch06", "ranch07",
            "ranch08", "marshal01", "marshal02", "marshal03", "gun01", "gun02", "gun03",
            "gun05", "home01", "home03", "home02_ranch01", "home02_ranch03", "home02_son01",
            "home02_son02", "home02_son03", "home02_wife02", "home02_wife03", "mexarmy01",
            "mexarmy02", "mexarmy03", "mexarmy04", "mexarmy05", "mexgirl01", "mexgirl03",
            "rebel02", "rebel03", "rebel04", "rebel05", "rebel06", "outlaw01", "outlaw02",
            "outlaw03", "merchant01", "merchant02", "merchant03", "merchant04", "merchant05",
            "fbi01", "fbi02", "fbi04", "fbi05", "fort01", "fort02", "grave01", "grave02",
            "grave03", "native03", "remember04", "rcm_bonnie3"};
        names_.clear();
        running_.clear();
        for (const char* name : defaults) add(name);
        std::string token;
        for (const char* p = extra ? extra : "";; ++p) {
            const char c = *p;
            if (c == ',' || c == ';' || c == ' ' || c == '\t' || c == '\0') {
                add(token.c_str());
                token.clear();
                if (c == '\0') break;
            } else {
                token.push_back(c);
            }
        }
    }

    std::size_t count() const { return names_.size(); }

    static bool missionScript(std::string_view name) {
        return name.starts_with("ranch") || name.starts_with("marshal") ||
               name.starts_with("gun0") || name.starts_with("home") ||
               name.starts_with("mexarmy") || name.starts_with("mexgirl") ||
               name.starts_with("rebel") || name.starts_with("outlaw") ||
               name.starts_with("merchant") || name.starts_with("fbi") ||
               name.starts_with("fort0") || name.starts_with("grave0") ||
               name.starts_with("rcm_") || name == "intro01" || name == "native03" ||
               name == "remember04" || name == "twinrocks" || name == "twinrocks_escort" ||
               name == "cochinay_z" || name == "nosalida" || name == "pr_end";
    }

    const char* activeCampaign() const {
        for (std::size_t i = 0; i < names_.size(); ++i) {
            if (running_[i] > 0 && missionScript(names_[i]))
                return names_[i].c_str();
        }
        for (std::size_t i = 0; i < names_.size(); ++i) {
            if (running_[i] > 0 && names_[i] != "pause" && names_[i] != "pressstart" &&
                names_[i] != "pr_end")
                return names_[i].c_str();
        }
        return "";
    }

    template <class Running, class Emit>
    void update(const Sample& s, Running&& isRunning, Emit&& emit) {
        const bool logLines = lines_ < MaxLines;
        if (logLines) {
            if (!seen_) {
                seen_ = true;
                out(emit, s, "start: actor %d dead %d cutscene %d controllable %d faded %d paused %d",
                    s.local, s.dead ? 1 : 0, s.cutscene ? 1 : 0, s.controllable ? 1 : 0,
                    s.faded ? 1 : 0, s.paused ? 1 : 0);
            } else {
                if (s.local != prev_.local) out(emit, s, "player actor %d -> %d", prev_.local, s.local);
                if (s.local && s.local == prev_.local) {
                    const float dx = s.pos.x - prev_.pos.x, dy = s.pos.y - prev_.pos.y,
                                dz = s.pos.z - prev_.pos.z;
                    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (dist > JumpMeters)
                        out(emit, s, "position jump %.0f m from (%.0f,%.0f,%.0f)", dist, prev_.pos.x,
                            prev_.pos.y, prev_.pos.z);
                }
                if (s.dead != prev_.dead) out(emit, s, "player %s", s.dead ? "DEAD" : "alive again");
                if (s.cutscene != prev_.cutscene) out(emit, s, "cutscene %s", s.cutscene ? "on" : "off");
                if (s.controllable != prev_.controllable)
                    out(emit, s, "player control %s", s.controllable ? "on" : "off");
                if (s.faded != prev_.faded) out(emit, s, "screen %s", s.faded ? "faded out" : "visible");
                if (s.paused != prev_.paused) out(emit, s, "game %s", s.paused ? "paused" : "resumed");
            }
        }
        seen_ = true;
        prev_ = s;
        if (!polled_ || s.now - lastPoll_ >= PollMs) {
            polled_ = true;
            lastPoll_ = s.now;
            for (std::size_t i = 0; i < names_.size(); ++i) {
                const signed char now = isRunning(names_[i]) ? 1 : 0;
                if (now == running_[i]) continue;
                if (logLines) {
                    if (running_[i] < 0) {
                        if (now) {
                            out(emit, s, "script \"%s\" already running", names_[i].c_str());
                            if (missionScript(names_[i]))
                                out(emit, s, "campaign candidate \"%s\"", names_[i].c_str());
                        }
                    } else {
                        out(emit, s, "script \"%s\" %s", names_[i].c_str(), now ? "STARTED" : "ended");
                        if (now && names_[i] != "pause" && names_[i] != "pressstart")
                            out(emit, s, "campaign candidate \"%s\"", names_[i].c_str());
                    }
                }
                running_[i] = now;
            }
        }
    }

private:
    void add(const char* name) {
        std::string clean;
        for (const char* p = name; *p && clean.size() < 47; ++p) {
            const char c = *p;
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                c == '_' || c == '.' || c == '-')
                clean.push_back(c);
        }
        if (clean.empty() || names_.size() >= MaxNames) return;
        for (const auto& known : names_)
            if (known == clean) return;
        names_.push_back(clean);
        running_.push_back(-1);
    }

    template <class Emit, class... Args>
    void out(Emit&& emit, const Sample& s, const char* format, Args... args) {
        char body[192], line[320];
        std::snprintf(body, sizeof body, format, args...);
        std::snprintf(line, sizeof line, "Probe t=%llu pos=(%.0f,%.0f,%.0f) ui=%d: %s",
                      static_cast<unsigned long long>(s.now), s.pos.x, s.pos.y, s.pos.z,
                      s.ui ? 1 : 0, body);
        ++lines_;
        emit(static_cast<const char*>(line));
        if (lines_ == MaxLines) emit("Probe: line limit reached, no more probe lines this session");
    }

    std::vector<std::string> names_;
    std::vector<signed char> running_;
    Sample prev_{};
    u64 lastPoll_{};
    std::size_t lines_{};
    bool seen_{}, polled_{};
};

bool& resumeOnline() {
    static bool value{};
    return value;
}

std::atomic<int> lowLevelHookState{};   // 0 starting, 1 installed, -1 failed
std::atomic<int> diGateState{};   // 0 not installed, 1 installed, -1 failed

class Gameplay {
public:
    explicit Gameplay(std::filesystem::path game)
        : log_(game / L"RDRCoop.log"), ini_((game / L"RDRCoop.ini").string()) {
        std::array<char, 32> server{};
        GetPrivateProfileStringA("Network", "Server", "127.0.0.1",
                                 server.data(), static_cast<DWORD>(server.size()), ini_.c_str());
        server_ = validSessionAddress(server.data()) ? server.data() : "127.0.0.1";
        std::array<char, PlayerNameBytes> nameBuf{};
        GetPrivateProfileStringA("Player", "Name", "Player",
                                 nameBuf.data(), static_cast<DWORD>(nameBuf.size()), ini_.c_str());
        playerName_ = nameBuf.data()[0] ? nameBuf.data() : "Player";
        network_.setLocalName(playerName_);
        doorSyncEnabled_ = GetPrivateProfileIntA("Sync", "Doors", 0, ini_.c_str()) != 0;
        npcSyncEnabled_ = GetPrivateProfileIntA("Sync", "Npcs", 0, ini_.c_str()) != 0;
        propSyncEnabled_ = GetPrivateProfileIntA("Sync", "Props", 0, ini_.c_str()) != 0;
        if (doorSyncEnabled_) log(log_, "Door sync enabled by RDRCoop.ini");
        if (npcSyncEnabled_) log(log_, "Host-authoritative NPC sync enabled by RDRCoop.ini");
        if (propSyncEnabled_) log(log_, "Host-authoritative prop sync enabled by RDRCoop.ini");
        pauseMode_ = std::clamp(
            static_cast<int>(GetPrivateProfileIntA("Pause", "Mode", 2, ini_.c_str())), 0, 2);
        log(log_, "Pause mode %d (0 = game default, 1 = no pause while online, 2 = keep the world running)",
            pauseMode_);
        netDiagEnabled_ = GetPrivateProfileIntA("Diag", "Net", 1, ini_.c_str()) != 0;
        const int lawFaction = static_cast<int>(GetPrivateProfileIntA("Law", "ReplicaFaction", -1, ini_.c_str()));
        const bool lawDump = GetPrivateProfileIntA("Law", "Dump", 0, ini_.c_str()) != 0;
        replica_.configureLaw(lawFaction, lawDump);
        log(log_, "Network diagnostics %s ([Diag] Net=0 turns it off); law experiments: faction %d, dump %d",
            netDiagEnabled_ ? "on" : "off", lawFaction, lawDump ? 1 : 0);
        probeEnabled_ = GetPrivateProfileIntA("Probe", "Missions", 1, ini_.c_str()) != 0;
        std::array<char, 512> probeScripts{};
        GetPrivateProfileStringA("Probe", "Scripts", "", probeScripts.data(),
                                 static_cast<DWORD>(probeScripts.size()), ini_.c_str());
        probe_.configure(probeScripts.data());
        log(log_, "Mission probe %s (%zu script names; [Probe] Missions=0 turns it off, Scripts=a,b adds names)",
            probeEnabled_ ? "on" : "off", probe_.count());
        log(log_, "Activated ScriptHook callback on target build %lu",
            static_cast<unsigned long>(TargetBuild));
        log(log_, "Fame syncs from the host. Money, honor, bounty and wanted stay local.");
        if (resumeOnline() && network_.mode() == Mode::Offline) {
            if (network_.open(Mode::Guest, server_.c_str())) {
                log(log_, "Reconnecting %s:%hu after script restart", server_.c_str(), Port);
            } else {
                setError("Could not reconnect after script restart.");
            }
        }
    }

    void frame(std::span<const DWORD> keys, u64 now) {
        const Actor local = playerActor();
        const bool cutscene = local && native<BOOL>(N::CutscenePlaying);
        const bool online = network_.mode() != Mode::Offline;
        const bool pausedRaw = native<BOOL>(N::IsPaused) != FALSE;
        bool paused = pausedRaw;
        if (pausedRaw && online && pauseMode_ == 2) {
            // Experiment: ask the game to resume while its pause menu is still open.
            native<void>(N::UnpauseGame);
            paused = native<BOOL>(N::IsPaused) != FALSE;
            if (pauseLogs_ < 6) {
                ++pauseLogs_;
                log(log_, "Pause mode 2: UnpauseGame called, still paused afterwards: %d", paused ? 1 : 0);
            }
        }
        // Mode 2 clears IS_PAUSED so the world keeps running. The pause script
        // stays up, and SET_PLAYER_CONTROL is what stops WASD and the camera.
        const bool pauseMenu = pausedRaw ||
            native<BOOL>(N::NamedScriptRunning, "pause") != FALSE;
        updatePlayerControlLock(local != 0, pauseMenu, cutscene);
        if (pausedRaw != lastPausedRaw_) {
            lastPausedRaw_ = pausedRaw;
            if (pauseTransitionLogs_ < 20) {
                ++pauseTransitionLogs_;
                log(log_, "Game %s (online %d, mode %d)", pausedRaw ? "paused" : "resumed",
                    online ? 1 : 0, pauseMode_);
            }
        }
        const bool canPlay = local && !cutscene && !paused;
        {
            MissionProbe::Sample sample{};
            sample.now = now;
            sample.local = local;
            sample.cutscene = cutscene;
            sample.paused = pausedRaw;
            sample.ui = uiCapturesInput();
            sample.faded = native<BOOL>(N::HudIsFaded) != FALSE;
            if (local && valid(local)) {
                sample.dead = native<BOOL>(N::IsDead, local) != FALSE;
                sample.controllable = native<BOOL>(N::IsPlayerControllable, 0) != FALSE;
                sample.pos = position(local);
            }
            probe_.update(
                sample,
                [](const std::string& name) {
                    return native<BOOL>(N::NamedScriptRunning, name.c_str()) != FALSE;
                },
                [this](const char* line) {
                    if (probeEnabled_) log(log_, "%s", line);
                });
        }
        const auto previous = active_;
        if (local) {
            active_ = characterOf(local);
            if (saveGap_) {
                saveGap_ = false;
                log(log_, "Save/load: local actor restored, session kept");
            }
        } else {
            active_ = NoCharacter;
            requested_ = NoCharacter;
            if (lastLocal_ && network_.mode() != Mode::Offline && !saveGap_) {
                saveGap_ = true;
                log(log_, "Save/load: local actor lost, keeping the co-op session");
            }
            if (replica_.actor()) replica_.reset();
        }
        noteHudError();
        if (network_.mode() != Mode::Offline && network_.timedOut() && now >= nextReconnectLog_) {
            nextReconnectLog_ = now + 4000;
            log(log_, "Reconnect: still waiting for %s:%hu", server_.c_str(), Port);
        }
        if (canPlay && (GetAsyncKeyState('H') & 1) && !uiCapturesInput()) {
            whistleUntil_ = now + 20000;
            if (network_.connected()) network_.queueEvent(EventKind::Whistled, 0, 0);
            log(log_, "Whistle: calling horse");
        }
        if (local) {
            const bool dead = native<BOOL>(N::IsDead, local) != FALSE;
            if (dead && !localDead_) network_.queueEvent(EventKind::Died, 0, 0);
            localDead_ = dead;
            const bool shooting = native<BOOL>(N::IsShooting, local) != FALSE ||
                                  native<BOOL>(N::BlindFiring, local) != FALSE ||
                                  native<BOOL>(N::LeftMouse) != FALSE;
            if (network_.connected() && now >= nextShotEvent_ && !uiCapturesInput() &&
                weaponDrawn(local) && shooting) {
                const auto weapon = native<int>(N::WeaponInHand, local);
                if (knownWeapon(static_cast<i16>(weapon))) {
                    nextShotEvent_ = now + 120;
                    network_.queueEvent(EventKind::ShotFired, static_cast<i16>(weapon), 0);
                }
            }
        }
        if (local != lastLocal_ || active_ != previous) {
            if (local != lastLocal_) {
                doors_.reset();
                npcs_.reset();
                props_.reset();
            }
            lastLocal_ = local;
            if (local) {
                const auto model = native<int>(N::ActorEnum, local);
                log(log_, "Local story actor %d, model %d, outfit %d", local, model, outfit(local, model));
                feedback_.clear();
            }
        }
        for (auto key : keys) handleKey(key, local, canPlay, now);
        updatePlayerControlLock(local != 0, pauseMenu, cutscene);
        if (canPlay) applySelection(local, now);

        syncHealth(local, now);
        network_.poll(now, local && !cutscene && network_.mode() != Mode::Offline
            ? capture(local, network_.mode(), attachment_, now < whistleUntil_) : std::nullopt);
        ingest();
        if (netDiagEnabled_) {
            NetDiag::Sample diag{};
            diag.now = now;
            diag.connected = network_.connected();
            diag.canPlay = canPlay;
            diag.replica = replica_.actor() != 0;
            diag.receivedAt = network_.receivedAt();
            diag.latestTick = network_.latestTick();
            diag.sentTick = network_.sentTick();
            netDiag_.update(diag, [this](const char* line) { log(log_, "%s", line); });
        }
        if (doorSyncEnabled_) {
            doors_.apply(now, network_);
            doors_.scan(local, now, network_);
        } else {
            network_.takeDoors();
        }
        npcs_.update(npcSyncEnabled_, local, replica_.actor(), replica_.mountActor(),
                     now, network_, log_);
        props_.update(propSyncEnabled_, local, now, network_);
        for (const auto& chat : network_.takeChats())
            pushChat(chat.sender.data(), chat.text.data(), now);
        for (const auto& event : network_.takeEvents()) handleEvent(event, local, now);
        applyPendingDamage(local);
        publishWorld(now);
        applyWorld(now);
        if (canPlay) render(local, now);
        if (hud_) overlay(local, now);
        renderChat(now);
        menuVisibleForInput.store(hud_, std::memory_order_relaxed);
        addressEditingForInput.store(addressDraft_.has_value(), std::memory_order_relaxed);
        textInputForInput.store(chatOpen_ || nameDraft_.has_value(), std::memory_order_relaxed);
        multiplayerForInput.store(online, std::memory_order_relaxed);
        // Esc and M open the pause menu and the map, which freeze the world. While online the
        // keys are hidden from the game, except in cutscenes or when it is already paused (so a
        // menu opened by other means, such as losing focus, can still be closed).
        blockPauseKeysForInput.store(pauseMode_ == 1 && online && local && !cutscene && !pausedRaw,
                                     std::memory_order_relaxed);
    }

private:
    // True while the HUD or the chat box is on screen. Cutscenes are left alone: the game's
    // scripts own the player's control state there.
    bool uiCapturesInput() const { return hud_ || chatOpen_; }

    // Takes movement/combat/interaction away from the player while the game is paused or the
    // HUD / chat is open. The keyboard hook only sees window messages, but the game reads its
    // actions through DirectInput, so this native is what actually stops the character.
    void updatePlayerControlLock(bool hasPlayer, bool paused, bool cutscene) {
        const bool shouldLock = hasPlayer && (paused || (uiCapturesInput() && !cutscene));
        if (shouldLock) {
            gameInputLocked_ = true;
            // Checked every frame: a script may hand control back while the UI is still open.
            if (native<BOOL>(N::IsPlayerControllable, 0) != FALSE) {
                native<void>(N::SetPlayerControl, 0, FALSE, 0, FALSE);
                playerWasControllable_ = true;   // we are the ones who disabled it
            }
            return;
        }
        if (!gameInputLocked_) return;
        gameInputLocked_ = false;
        // Only give control back if we took it, the player still exists and no cutscene has
        // started meanwhile (the game restores control itself after a cutscene).
        const bool restore = playerWasControllable_ && hasPlayer && !cutscene;
        playerWasControllable_ = false;
        if (restore && native<BOOL>(N::IsPlayerControllable, 0) == FALSE)
            native<void>(N::SetPlayerControl, 0, TRUE, 0, FALSE);
    }

    void cycle(Actor local, bool canPlay, u64 now) {
        if (!local) {
            feedback_ = "Waiting for your Story Mode character.";
            return;
        }
        if (!canPlay) {
            feedback_ = "Resume gameplay to change character.";
            return;
        }
        if (native<BOOL>(N::IsRiding, local)) {
            feedback_ = "Dismount before changing character.";
            return;
        }
        requested_ = requested_ == NoCharacter
            ? (active_ == NoCharacter ? 0 : (active_ + 1) % Characters.size())
            : (requested_ + 1) % Characters.size();
        requestedAt_ = now;
        switched_ = false;
        feedback_.clear();
        const auto& choice = Characters[requested_];
        native<void>(N::RequestActor, choice.model, TRUE, FALSE);
        log(log_, "Selected %s (%d / %d)", choice.name, choice.model, choice.outfit);
    }

    void beginAddressEdit() {
        row_ = 0;
        addressDraft_ = server_;
        replaceAddress_ = true;
        feedback_.clear();
    }

    void editAddress(DWORD key) {
        auto& draft = *addressDraft_;
        if (key == VK_ESCAPE) {
            addressDraft_.reset();
            feedback_.clear();
            return;
        }
        if (key == VK_RETURN) {
            if (!validSessionAddress(draft.c_str())) {
                feedback_ = "Enter a valid LAN, Radmin, or localhost IPv4 address.";
                setError(feedback_.c_str());
                replaceAddress_ = true;
                return;
            }
            if (draft != server_ && network_.mode() != Mode::Offline) network_.close();
            server_ = draft;
            WritePrivateProfileStringA("Network", "Server", server_.c_str(), ini_.c_str());
            addressDraft_.reset();
            feedback_.clear();
            row_ = 1;
            return;
        }
        if (key == VK_BACK) {
            if (replaceAddress_) draft.clear();
            else if (!draft.empty()) draft.pop_back();
        } else {
            char character{};
            if (key >= '0' && key <= '9') character = static_cast<char>(key);
            else if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9)
                character = static_cast<char>('0' + key - VK_NUMPAD0);
            else if (key == VK_DECIMAL || key == VK_OEM_PERIOD) character = '.';
            if (!character) return;
            if (replaceAddress_) draft.clear();
            if (draft.size() < 15) draft.push_back(character);
        }
        replaceAddress_ = false;
        feedback_.clear();
    }

    static char asciiFromKey(DWORD key) {
        BYTE state[256]{};
        if (!GetKeyboardState(state)) return 0;
        WORD ch{};
        const UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
        if (ToAscii(key, scan, state, &ch, 0) != 1) return 0;
        const char ascii = static_cast<char>(ch & 0xff);
        return (ascii >= 32 && ascii <= 126) ? ascii : 0;
    }

    void beginNameEdit() {
        row_ = 3;
        nameDraft_ = playerName_;
        replaceName_ = true;
        feedback_.clear();
    }

    void editName(DWORD key) {
        auto& draft = *nameDraft_;
        if (key == VK_ESCAPE) {
            nameDraft_.reset();
            feedback_.clear();
            return;
        }
        if (key == VK_RETURN) {
            if (draft.empty()) {
                feedback_ = "Enter a non-empty player name.";
                replaceName_ = true;
                return;
            }
            playerName_ = draft;
            WritePrivateProfileStringA("Player", "Name", playerName_.c_str(), ini_.c_str());
            network_.setLocalName(playerName_);
            nameDraft_.reset();
            feedback_.clear();
            return;
        }
        if (key == VK_BACK) {
            if (replaceName_) draft.clear();
            else if (!draft.empty()) draft.pop_back();
        } else if (const char c = asciiFromKey(key)) {
            if (replaceName_) draft.clear();
            if (draft.size() < PlayerNameBytes - 1) draft.push_back(c);
        } else {
            return;
        }
        replaceName_ = false;
        feedback_.clear();
    }

    void pushChat(const char* sender, const char* text, u64 now) {
        if (!sender || !sender[0] || !text || !text[0]) return;
        chatLog_.push_back({sender, text, now});
        if (chatLog_.size() > 6) chatLog_.erase(chatLog_.begin());
    }

    // The keyboard belongs to the chat while it is open: only Enter (send) or the key that
    // opened it (/) closes it. Esc does nothing. Holding / to open it repeats the key, so
    // presses right after opening are ignored.
    void editChat(DWORD key, u64 now) {
        if (key == VK_OEM_2) {
            if (now - chatOpenedAt_ >= 700) {
                chatOpen_ = false;
                chatDraft_.clear();
            }
            return;
        }
        if (key == VK_ESCAPE) return;
        if (key == VK_RETURN) {
            if (!chatDraft_.empty()) {
                network_.sendChat(chatDraft_);
                pushChat(playerName_.c_str(), chatDraft_.c_str(), now);
            }
            chatOpen_ = false;
            chatDraft_.clear();
            return;
        }
        if (key == VK_BACK) {
            if (!chatDraft_.empty()) chatDraft_.pop_back();
            return;
        }
        if (const char c = asciiFromKey(key)) {
            if (chatDraft_.size() < ChatTextBytes - 1) chatDraft_.push_back(c);
        }
    }

    void handleKey(DWORD key, Actor local, bool canPlay, u64 now) {
        if (chatOpen_) { editChat(key, now); return; }
        if (key == VK_F9) {
            hud_ = !hud_;
            if (!hud_) {
                addressDraft_.reset();
                nameDraft_.reset();
                feedback_.clear();
            }
            return;
        }
        if (key == VK_OEM_2 && !hud_ && canPlay) {
            chatOpen_ = true;
            chatOpenedAt_ = now;
            chatDraft_.clear();
            return;
        }
        if (hud_ && addressDraft_) { editAddress(key); return; }
        if (hud_ && nameDraft_) { editName(key); return; }
        if (key == VK_ESCAPE && hud_) {
            hud_ = false;
            feedback_.clear();
            return;
        }
        if (!hud_) return;
        if (key == VK_UP || key == VK_DOWN || key == VK_TAB) {
            row_ = (row_ + (key == VK_UP ? 3 : 1)) % 4;
        } else if (key == VK_RETURN) {
            if (row_ == 0) beginAddressEdit();
            else if (row_ == 1) toggleJoin();
            else if (row_ == 2) cycle(local, canPlay, now);
            else beginNameEdit();
        }
    }

    void toggleJoin() {
        if (network_.mode() == Mode::Offline && !validSessionAddress(server_.c_str())) {
            beginAddressEdit();
            feedback_ = "Enter a localhost, LAN or Radmin IPv4 address.";
            setError(feedback_.c_str());
            return;
        }
        feedback_.clear();
        if (network_.mode() != Mode::Offline) {
            resumeOnline() = false;
            network_.close();
        } else if (network_.open(Mode::Guest, server_.c_str())) {
            resumeOnline() = true;
            log(log_, "Connecting %s:%hu", server_.c_str(), Port);
        } else {
            log(log_, "Winsock error %d for %s:%hu", network_.error(), server_.c_str(), Port);
            feedback_ = "Could not open UDP socket.";
            setError(feedback_.c_str());
        }
        replica_.reset();
        history_ = {};
        mountHistory_ = {};
        doors_.reset();
        npcs_.reset();
        props_.reset();
        serial_.reset();
        lastConnected_ = false;
        generation_ = network_.generation();
        remoteHealth_.reset();
        remoteHealthPending_ = false;
        pendingDamage_.reset();
        localHealthKnown_ = false;
    }

    void applySelection(Actor local, u64 now) {
        if (requested_ == NoCharacter) return;
        const auto& choice = Characters[requested_];
        if (active_ == requested_) {
            log(log_, "Local selection confirmed: %s (%d / %d), handle %d",
                choice.name, choice.model, choice.outfit, local);
            requested_ = NoCharacter;
        } else if (now - requestedAt_ > StreamTimeout) {
            log(log_, "Local selection did not take: %s; game reports model %d outfit %d",
                choice.name, native<int>(N::ActorEnum, local),
                native<int>(N::ActorVariation, local));
            feedback_ = "Character change did not complete.";
            setError(feedback_.c_str());
            requested_ = NoCharacter;
        } else if (!switched_ && native<BOOL>(N::ActorLoaded, choice.model, 0)) {
            switched_ = true;
            const int current = native<int>(N::ActorEnum, local);
            // The PC native DB declares both SWITCH_PLAYER_TO_ENUM slots as ints.
            if (current != choice.model)
                native<void>(N::SwitchPlayer, choice.model, choice.outfit);
            else
                native<void>(N::SetVariation, local, choice.outfit);
        }
    }

    bool weaponDrawn(Actor actor) const {
        return native<BOOL>(N::IsWeaponDrawn, actor) != FALSE ||
               native<int>(N::WeaponInHand, actor) >= 0;
    }

    void handleEvent(const Event& event, Actor local, u64 now) {
        switch (event.kind) {
            case EventKind::ShotFired:
                shotFlash_ = now + 1200;
                replica_.noteShot(event.first);
                if (now >= nextShotLog_) {
                    nextShotLog_ = now + 1000;
                    log(log_, "Peer fired weapon %d (t=%llu)", int(event.first),
                        static_cast<unsigned long long>(now));
                }
                break;
            case EventKind::Health:
                remoteHealth_ = static_cast<u16>(event.first);
                replica_.setPeerDown(*remoteHealth_ == 0);
                remoteHealthPending_ = !replica_.applyHealth(*remoteHealth_);
                break;
            case EventKind::Damage:
                if (!setActorHealthPermille(local, static_cast<u16>(event.first), true))
                    pendingDamage_ = std::min(pendingDamage_.value_or(1000),
                                              static_cast<u16>(event.first));
                break;
            case EventKind::Died:
                log(log_, "Peer died (t=%llu)", static_cast<unsigned long long>(now));
                feedback_ = "Player 2 is down.";
                remoteHealth_ = 0;
                replica_.setPeerDown(true);
                remoteHealthPending_ = !replica_.applyHealth(0);
                break;
            case EventKind::Whistled:
                peerWhistleUntil_ = now + 20000;
                log(log_, "Peer whistled for a horse");
                break;
            default: break;
        }
    }

    void syncHealth(Actor local, u64 now) {
        if (!network_.connected()) {
            localHealthKnown_ = false;
            nextHealthAt_ = 0;
            return;
        }
        const auto health = actorHealthPermille(local);
        if (!health || (localHealthKnown_ && *health == localHealth_ && now < nextHealthAt_))
            return;
        if (network_.queueEvent(EventKind::Health, static_cast<i16>(*health), 0)) {
            localHealth_ = *health;
            localHealthKnown_ = true;
            nextHealthAt_ = now + 2000;
        }
    }

    void applyPendingDamage(Actor local) {
        if (pendingDamage_ && setActorHealthPermille(local, *pendingDamage_, true))
            pendingDamage_.reset();
    }

    // Host world state: the clock and weather the joiner is pulled onto. They
    // seed the same deterministic population system on both machines, which is
    // how ambient peds, shop hours and patrols line up without any actor being
    // streamed - the script-layer equivalent of RAGE's host data sync.
    void publishWorld(u64 now) {
        if (!network_.worldAuthority() || !network_.connected() || now < nextWorldSend_)
            return;
        nextWorldSend_ = now + 1000;
        const auto time = native<int>(N::GetTimeOfDay);
        const auto weather = native<int>(N::GetWeather);
        if (time <= 0 || weather < 0 || weather >= 6) return;
        WorldState world{};
        world.timeOfDay = static_cast<u32>(time);
        world.weather = static_cast<u8>(weather);
        if (const auto fame = readFame()) world.fame = *fame;
        const char* mission = probe_.activeCampaign();
        if (mission[0]) {
            campaignName_ = mission;
            world.campaign = localDead_ ? CampaignFailed : CampaignStarted;
        } else if (!campaignName_.empty()) {
            world.campaign = CampaignEnded;
        }
        if (!campaignName_.empty()) {
            const auto n = std::min(campaignName_.size(), CampaignNameBytes - 1);
            std::memcpy(world.campaignName.data(), campaignName_.data(), n);
        }
        if (!mission[0] && world.campaign == CampaignEnded) campaignName_.clear();
        network_.submitWorld(world);
    }

    void applyWorld(u64 now) {
        const auto& world = network_.world();
        if (!world || now - network_.worldReceivedAt() > 5000 || now < nextWorldApply_) return;
        nextWorldApply_ = now + 1000;
        if (int(world->weather) != appliedWeather_) {
            native<void>(N::SetWeather, int(world->weather), 3);
            appliedWeather_ = int(world->weather);
            log(log_, "World sync: weather %d", appliedWeather_);
        }
        if (!network_.worldAuthority() && world->fame >= 0 && world->fame != appliedFame_) {
            writeFame(world->fame);
            appliedFame_ = world->fame;
            log(log_, "World sync: fame %d (money/honor/bounty unchanged)", appliedFame_);
        }
        if (world->campaign != appliedCampaign_ ||
            std::strncmp(world->campaignName.data(), appliedCampaignName_.data(),
                         CampaignNameBytes) != 0) {
            appliedCampaign_ = world->campaign;
            appliedCampaignName_ = world->campaignName;
            const char* label = world->campaign == CampaignStarted ? "started" :
                                world->campaign == CampaignFailed ? "failed" :
                                world->campaign == CampaignEnded ? "ended" : "idle";
            log(log_, "Campaign %s \"%s\"", label, world->campaignName.data());
            if (world->campaign == CampaignStarted)
                feedback_ = "Host mission started.";
            else if (world->campaign == CampaignFailed)
                feedback_ = "Host mission failed.";
            else if (world->campaign == CampaignEnded)
                feedback_ = "Host mission ended.";
        }
        const int hostMinutes = native<int>(N::TimeMinutes, int(world->timeOfDay));
        const int localMinutes = native<int>(N::TimeMinutes, native<int>(N::GetTimeOfDay));
        if (hostMinutes < 0 || hostMinutes >= 1440 || localMinutes < 0 || localMinutes >= 1440)
            return;
        // Under ten minutes of drift is not worth a visible sky jump; the clock
        // only needs to agree well enough to seed the same population schedule.
        if (std::abs(std::remainder(float(hostMinutes - localMinutes), 1440.f)) <= 10.f) return;
        native<void>(N::SetTimeOfDay, int(world->timeOfDay));
        log(log_, "World sync: clock %02d:%02d (was %02d:%02d)", hostMinutes / 60,
            hostMinutes % 60, localMinutes / 60, localMinutes % 60);
    }

    void ingest() {
        if (generation_ != network_.generation()) {
            replica_.reset();
            history_ = {};
            mountHistory_ = {};
            doors_.reset();
            npcs_.reset();
            props_.reset();
            serial_.reset();
            remoteHealth_.reset();
            remoteHealthPending_ = false;
            pendingDamage_.reset();
            localHealthKnown_ = false;
            generation_ = network_.generation();
            if (network_.timedOut())
                log(log_, "No server reply from %s:%hu within %llu ms", server_.c_str(),
                    Port, static_cast<unsigned long long>(ConnectTimeoutMs));
        }
        if (network_.connected() != lastConnected_) {
            lastConnected_ = network_.connected();
            log(log_, lastConnected_ ? "Peer connected" : "Peer disconnected or timed out");
            if (lastConnected_) {
                resumeOnline() = true;
                // Late join: dump current health and host world immediately,
                // then keep the periodic deltas.
                localHealthKnown_ = false;
                nextHealthAt_ = 0;
                nextWorldSend_ = 0;
                nextWorldApply_ = 0;
                if (!statsLogged_) {
                    statsLogged_ = true;
                    const auto money = readStoryStat(StatMoney);
                    const auto honor = readStoryStat(StatHonor);
                    const auto fame = readFame();
                    log(log_, "Local stats money %.0f honor %.0f fame %d; bounty/wanted stay local",
                        money ? *money : -1.f, honor ? *honor : -1.f, fame ? int(*fame) : -1);
                }
            }
        }
        for (const auto& received : network_.takeReceived()) {
            const auto& sample = received.sample;
            if (remoteModel_ != sample.model) {
                history_ = {};
                mountHistory_ = {};
                remoteModel_ = sample.model;
            }
            remoteVariation_ = sample.variation;
            if (history_.push(sample.tick, sample.pose)) {
                serial_ = sample.tick;
                if ((sample.activity & Mounted) || (sample.activity & HorsePresent))
                    mountHistory_.push(sample.tick, sample.mountPose, sample.mountModel);
                else
                    mountHistory_.clear();
            }
        }
    }

    void render(Actor local, u64 now) {
        const auto& state = network_.remote();
        // Keep the puppet while the UDP session is alive. Heartbeats hold
        // connected() for 5 s; hiding at 900 ms destroyed and respawned John.
        if (!network_.connected() || !state || !serial_) {
            if (replica_.dead()) return;
            if (replica_.actor()) {
                log(log_, "Net t=%llu: replica hidden, session down or no state",
                    static_cast<unsigned long long>(now));
                replica_.reset();
            }
            return;
        }
        // Render on the peer's own tick with a playout delay, instead of on
        // "time since the last packet arrived" - arrival jitter was what the
        // old 3 m snap threshold existed to hide.
        const auto tick = network_.playoutTick(now);
        const auto fraction = network_.playoutFraction(now);
        const auto step = static_cast<float>(StateSendIntervalMs) / 1000.f;
        const auto pose = history_.sample(tick, fraction, step);
        if (!pose) return;
        std::optional<RenderPose> mountPose;
        const bool horseVisible = pose->attachmentRevision ||
            (state->activity & HorsePresent) || now < peerWhistleUntil_;
        if (horseVisible) {
            mountPose = mountHistory_.sample(tick, fraction, step);
            if (!mountPose && now < peerWhistleUntil_) {
                RenderPose fallback = *pose;
                fallback.model = JohnsWarHorse;
                fallback.attachmentRevision = 0;
                fallback.position[0] += 1.6f;
                mountPose = fallback;
            }
            // Horse interpolation can lag the player buffer after a whistle,
            // follow, or mount. Keep updating the partner even without a horse pose.
        }
        const std::string remoteTag = (state->pose.flags & TestPartner)
            ? std::string("Test partner") : network_.remoteName();
        const char* tag = remoteTag.c_str();
        auto renderedState = *state;
        if (pose->attachmentRevision) renderedState.activity |= Mounted;
        else renderedState.activity &= static_cast<u16>(~Mounted);
        if (horseVisible && !pose->attachmentRevision)
            renderedState.activity |= HorsePresent;
        const Actor relayedMount = renderedState.mountId
            ? npcs_.actorFor(renderedState.mountId) : 0;
        replica_.setPeerDown(remoteHealth_ && *remoteHealth_ == 0);
        replica_.update(now, *pose, mountPose ? &*mountPose : nullptr, renderedState,
                        local, relayedMount, position(local), network_, tag, log_);
        if (remoteHealthPending_ && replica_.actor())
            remoteHealthPending_ = !replica_.applyHealth(*remoteHealth_);
        if (replica_.dead() && remoteHealth_ && *remoteHealth_ > 0) {
            log(log_, "Replica died locally while peer health is %u; respawning",
                static_cast<unsigned>(*remoteHealth_));
            replica_.reset();
            remoteHealthPending_ = true;
        }
        nameTag(replica_.actor(), tag, log_, local);
    }

    void setError(const char* text) {
        error_ = text ? text : "";
        if (!error_.empty() && loggedError_ != error_) {
            loggedError_ = error_;
            log(log_, "%s", error_.c_str());
        }
    }

    const char* hudError() {
        if (network_.faultText()[0]) return network_.faultText();
        if (network_.error()) {
            formatFault(socketError_, sizeof(socketError_), Fault::Socket, 0, 0, network_.error());
            return socketError_;
        }
        if (diGateState.load(std::memory_order_acquire) < 0) return "Keyboard input gate failed.";
        if (lowLevelHookState.load(std::memory_order_acquire) < 0) return "Keyboard hook failed.";
        if (!error_.empty()) return error_.c_str();
        return nullptr;
    }

    void noteHudError() {
        const char* text = hudError();
        if (!text) {
            loggedError_.clear();
            if (network_.connected()) error_.clear();
            return;
        }
        if (loggedError_ != text) {
            loggedError_ = text;
            log(log_, "%s", text);
        }
    }

    void overlay(Actor local, u64 now) {
        const bool hasPeer = network_.connected() && network_.remote() && serial_;
        const bool online = network_.mode() != Mode::Offline;
        const char* errorLine = hudError();
        const char* status = errorLine && network_.fault() == Fault::Version ? "VERSION MISMATCH" :
            errorLine && network_.fault() == Fault::Build ? "GAME BUILD MISMATCH" :
            errorLine && (network_.fault() == Fault::NoReply || network_.timedOut()) ? "NO SERVER REPLY" :
            errorLine && network_.fault() == Fault::Lost ? "CONNECTION LOST" :
            hasPeer ? "CONNECTED" : network_.connected() ? "WAITING FOR PLAYER DATA" :
            online ? "CONNECTING" : network_.timedOut() ? "NO SERVER REPLY" : "OFFLINE";
        drawRect(0.191f, 0.186f, 0.352f, 0.318f, 17, 18, 22, 221, 0.04f);
        drawText(0.030f, 0.038f, "RDRCoop", 240, 218, 172, 255, Droid, HudTitleSize, Left);
        drawText(0.030f, 0.072f, status, 228, 223, 213, 255, Droid, HudBodySize, Left);

        char address[64]{}, character[100]{}, nameRow[64]{}, detail[128]{};
        if (addressDraft_) {
            sprintf_s(address, replaceAddress_ ? "Server IP   [%s]" : "Server IP   %s_",
                      addressDraft_->c_str());
        } else {
            sprintf_s(address, "Server IP   %s", server_.c_str());
        }
        sprintf_s(character, "Change character   %s", local ? characterName(active_) : "Loading");
        if (nameDraft_) {
            sprintf_s(nameRow, replaceName_ ? "Player Name [%s]" : "Player Name %s_",
                      nameDraft_->c_str());
        } else {
            sprintf_s(nameRow, "Player Name %s", playerName_.c_str());
        }
        const std::array<const char*, 4> labels{
            address, online ? "Disconnect" : "Join server", character, nameRow};
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const float y = 0.114f + 0.037f * static_cast<float>(i);
            if (i == row_) drawRect(0.191f, y, 0.329f, 0.033f, 105, 78, 42, 226, 0.08f);
            drawText(0.034f, y - 0.011f, labels[i], 255, 246, 224, 255, Droid, HudBodySize, Left);
        }

        if (requested_ != NoCharacter) {
            sprintf_s(detail, "Loading %s", characterName(requested_));
        } else if (now < shotFlash_) {
            sprintf_s(detail, "%s fired", network_.remoteName().c_str());
        } else if (errorLine) {
            sprintf_s(detail, "%s", errorLine);
        } else if (!feedback_.empty()) {
            sprintf_s(detail, "%s", feedback_.c_str());
        } else if (hasPeer) {
            const bool bot = network_.remote()->pose.flags & TestPartner;
            sprintf_s(detail, "%s: %s", bot ? "Test partner" : network_.remoteName().c_str(),
                      characterLabel(remoteModel_, remoteVariation_));
        } else if (!local) {
            sprintf_s(detail, "Waiting for your Story Mode character.");
        }
        if (detail[0])
            drawText(0.030f, 0.258f, detail, 240, 218, 172, 255, Droid, HudBodySize, Left);
        drawText(0.030f, 0.303f, addressDraft_ ? "Type IP    Enter  Save    Esc  Cancel" :
                 nameDraft_ ? "Type Name    Enter  Save    Esc  Cancel" :
                 "Up/Down  Select    Enter  Use    /  Chat    F9  Close",
                 230, 230, 230, 255, Droid, 0.020f, Left);
    }

    void renderChat(u64 now) {
        int visible = 0;
        for (const auto& entry : chatLog_) {
            if (chatOpen_ || now - entry.at < 12000) ++visible;
        }
        if (!visible && !chatOpen_) return;
        const float baseY = 0.62f;
        int row = 0;
        for (const auto& entry : chatLog_) {
            if (!chatOpen_ && now - entry.at >= 12000) continue;
            char line[176]{};
            sprintf_s(line, "%s: %s", entry.sender.c_str(), entry.text.c_str());
            const float y = baseY + 0.026f * static_cast<float>(row++);
            drawRect(0.22f, y + 0.011f, 0.40f, 0.024f, 15, 16, 20, 160, 0.04f);
            drawText(0.028f, y, line, 245, 240, 228, 255, Droid, 0.019f, Left);
        }
        if (chatOpen_) {
            const float inputY = baseY + 0.026f * static_cast<float>(row) + 0.008f;
            drawRect(0.22f, inputY + 0.012f, 0.40f, 0.028f, 25, 22, 18, 220, 0.04f);
            char prompt[160]{};
            sprintf_s(prompt, "Say: %s_", chatDraft_.c_str());
            drawText(0.028f, inputY, prompt, 255, 226, 168, 255, Droid, 0.020f, Left);
        }
    }

    struct ChatEntry { std::string sender, text; u64 at{}; };
    std::filesystem::path log_;
    std::string ini_, server_, playerName_{"Player"}, feedback_, error_, loggedError_;
    char socketError_[FaultTextBytes]{};
    std::optional<std::string> addressDraft_, nameDraft_;
    std::string chatDraft_;
    std::vector<ChatEntry> chatLog_;
    UdpSession network_;
    Replica replica_;
    MotionHistory history_;
    MotionHistory mountHistory_;
    DoorSynchronizer doors_;
    NpcSynchronizer npcs_;
    PropSynchronizer props_;
    LocalAttachment attachment_;
    std::optional<u32> serial_;
    Actor lastLocal_{};
    u64 requestedAt_{};
    u32 generation_{};
    u16 active_{NoCharacter}, requested_{NoCharacter};
    i16 remoteModel_{-1}, remoteVariation_{-1};
    std::optional<u16> remoteHealth_;
    std::optional<u16> pendingDamage_;
    u16 localHealth_{1000};
    u64 nextHealthAt_{}, nextShotEvent_{}, shotFlash_{}, nextShotLog_{}, chatOpenedAt_{};
    bool localDead_{}, localHealthKnown_{}, remoteHealthPending_{};
    bool doorSyncEnabled_{}, npcSyncEnabled_{}, propSyncEnabled_{};
    u64 nextWorldSend_{}, nextWorldApply_{};
    int appliedWeather_{-1};
    std::size_t row_{};
    bool hud_{}, replaceAddress_{true}, replaceName_{true}, chatOpen_{}, switched_{}, lastConnected_{};
    bool gameInputLocked_{}, playerWasControllable_{};
    int pauseMode_{2}, pauseLogs_{}, pauseTransitionLogs_{};
    bool lastPausedRaw_{};
    bool probeEnabled_{true}, netDiagEnabled_{true};
    MissionProbe probe_;
    NetDiag netDiag_;
    bool saveGap_{}, statsLogged_{};
    u64 whistleUntil_{}, peerWhistleUntil_{}, nextReconnectLog_{};
    i16 appliedFame_{-1};
    u8 appliedCampaign_{CampaignIdle};
    std::array<char, CampaignNameBytes> appliedCampaignName_{};
    std::string campaignName_;
};

std::mutex keyMutex;
std::array<DWORD, 32> pendingKeys{};
std::size_t queuedKeys{};
bool menuOwnsKey(DWORD key) {
    if (textInputForInput.load(std::memory_order_relaxed)) return true;
    if (key == VK_F9) return true;
    const bool menuVisible = menuVisibleForInput.load(std::memory_order_relaxed);
    if (key == VK_OEM_2 && !menuVisible) return true;
    if (key == VK_ESCAPE) return menuVisible;
    if (!menuVisible) return false;
    if (key == VK_UP || key == VK_DOWN || key == VK_TAB || key == VK_RETURN) return true;
    if (!addressEditingForInput.load(std::memory_order_relaxed)) return false;
    return key == VK_BACK || (key >= '0' && key <= '9') ||
           (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) ||
           key == VK_DECIMAL || key == VK_OEM_PERIOD;
}

bool queueMenuKey(DWORD key) {
    const std::lock_guard lock(keyMutex);
    if (queuedKeys == pendingKeys.size()) return false;
    pendingKeys[queuedKeys++] = key;
    return true;
}

LRESULT CALLBACK menuKeyboardProc(int code, WPARAM key, LPARAM details) {
    if (code != HC_ACTION || key > 255)
        return CallNextHookEx(nullptr, code, key, details);

    const auto flags = static_cast<ULONG_PTR>(details);
    const auto keyCode = static_cast<std::size_t>(key);
    const bool keyUp = (flags & (ULONG_PTR{1} << 31)) != 0;
    if (keyUp) {
        if (consumedMenuKeys[keyCode].exchange(false, std::memory_order_relaxed)) return 1;
    } else if (!(flags & (ULONG_PTR{1} << 29))) {
        const auto virtualKey = static_cast<DWORD>(key);
        const bool menuVisible = menuVisibleForInput.load(std::memory_order_relaxed);
        const bool textInput = textInputForInput.load(std::memory_order_relaxed);
        const bool block = menuVisible || textInput || menuOwnsKey(virtualKey);
        if (block) {
            if (menuOwnsKey(virtualKey) && !queueMenuKey(virtualKey))
                return CallNextHookEx(nullptr, code, key, details);
            consumedMenuKeys[keyCode].store(true, std::memory_order_relaxed);
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, key, details);
}

LRESULT CALLBACK menuMouseProc(int code, WPARAM message, LPARAM details) {
    if (code == HC_ACTION && menuVisibleForInput.load(std::memory_order_relaxed)) return 1;
    return CallNextHookEx(nullptr, code, message, details);
}

// The game reads Esc, M and the movement keys through DirectInput, so the WH_KEYBOARD hook above
// (window messages only) cannot stop them. A low-level hook runs before the input reaches the
// game and can swallow the keys while the HUD or the chat is open. It only acts while a window of
// this process has the keyboard focus, records nothing, and lets modifier keys, Win, Alt/Ctrl
// combinations and injected input through, so Alt+Tab, Task Manager and screen recorders still work.
std::array<std::atomic_bool, 256> consumedLowLevelKeys{};
std::atomic<HHOOK> lowLevelKeyboardHook{};
std::atomic<DWORD> lowLevelThreadId{};
std::atomic<DWORD> lowLevelHookError{};
std::atomic<int> lowLevelFirstSwallowed{};

bool lowLevelPassesKey(DWORD key) {
    switch (key) {
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_MENU: case VK_LMENU: case VK_RMENU:
    case VK_LWIN: case VK_RWIN:
    case VK_CAPITAL: case VK_NUMLOCK: case VK_SCROLL:
        return true;
    default:
        return false;
    }
}

bool gameHasKeyboardFocus() {
    const HWND foreground = GetForegroundWindow();
    if (!foreground) return false;
    DWORD process{};
    if (!GetWindowThreadProcessId(foreground, &process)) return false;
    return process == GetCurrentProcessId();
}

LRESULT CALLBACK lowLevelKeyboardProc(int code, WPARAM message, LPARAM details) {
    if (code != HC_ACTION || !details) return CallNextHookEx(nullptr, code, message, details);
    const auto& event = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(details);
    if (event.vkCode > 255) return CallNextHookEx(nullptr, code, message, details);
    const auto key = static_cast<DWORD>(event.vkCode);
    if (event.flags & LLKHF_UP) {
        if (consumedLowLevelKeys[key].exchange(false, std::memory_order_relaxed)) return 1;
        return CallNextHookEx(nullptr, code, message, details);
    }
    const bool passThrough = (event.flags & (LLKHF_INJECTED | LLKHF_ALTDOWN)) != 0 ||
                             lowLevelPassesKey(key) || !gameHasKeyboardFocus() ||
                             (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    if (!passThrough) {
        const bool owned = menuOwnsKey(key);
        const bool capture = owned || menuVisibleForInput.load(std::memory_order_relaxed) ||
                             textInputForInput.load(std::memory_order_relaxed);
        if (capture && (!owned || queueMenuKey(key))) {
            consumedLowLevelKeys[key].store(true, std::memory_order_relaxed);
            if (!lowLevelFirstSwallowed.load(std::memory_order_relaxed))
                lowLevelFirstSwallowed.store(static_cast<int>(key), std::memory_order_relaxed);
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, message, details);
}

DWORD WINAPI lowLevelHookThread(LPVOID) {
    MSG message;
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);   // create this thread's queue
    const HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, lowLevelKeyboardProc, pluginModule, 0);
    if (!hook) {
        lowLevelHookError.store(GetLastError(), std::memory_order_relaxed);
        lowLevelHookState.store(-1, std::memory_order_release);
        return 0;
    }
    lowLevelKeyboardHook.store(hook);
    lowLevelHookState.store(1, std::memory_order_release);
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (const HHOOK current = lowLevelKeyboardHook.exchange(nullptr)) UnhookWindowsHookEx(current);
    return 0;
}

void startLowLevelHook() {
    if (lowLevelThreadId.load()) return;
    DWORD id{};
    const HANDLE thread = CreateThread(nullptr, 0, lowLevelHookThread, nullptr, 0, &id);
    if (!thread) {
        lowLevelHookError.store(GetLastError(), std::memory_order_relaxed);
        lowLevelHookState.store(-1, std::memory_order_release);
        return;
    }
    lowLevelThreadId.store(id);
    CloseHandle(thread);
}

void stopLowLevelHook() {
    if (const HHOOK hook = lowLevelKeyboardHook.exchange(nullptr)) UnhookWindowsHookEx(hook);
    if (const DWORD id = lowLevelThreadId.exchange(0)) PostThreadMessageW(id, WM_QUIT, 0, 0);
}

// DirectInput gate. RDR.exe reads its keyboard through DirectInput 8 (it imports DirectInput8Create
// and no raw-input or GetAsyncKeyState call), and those reads bypass both hooks above. Every
// keyboard device made by dinput8 shares one vtable, so patching GetDeviceState and GetDeviceData
// there lets the plugin hide the keys from the game while the HUD or the chat is open. A key that
// was down while hidden stays hidden until it is released, so closing the HUD with Esc does not
// also pause the game.
struct DiDevCaps {
    DWORD size, flags, devType, axes, buttons, povs, ffSamplePeriod, ffMinTimeResolution,
          firmwareRevision, hardwareRevision, ffDriverVersion;
};
using DiGetDeviceStateFn = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, LPVOID);
using DiGetDeviceDataFn = HRESULT(STDMETHODCALLTYPE*)(void*, DWORD, void*, DWORD*, DWORD);
using DiGetCapabilitiesFn = HRESULT(STDMETHODCALLTYPE*)(void*, DiDevCaps*);

constexpr GUID DiIidDirectInput8A{0xBF798030, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
constexpr GUID DiIidDirectInput8W{0xBF798031, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
constexpr GUID DiGuidSysKeyboard{0x6F1D2B61, 0xD5A0, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};
constexpr DWORD DiDeviceTypeKeyboard = 0x13;
constexpr std::size_t DiKeyEscape = 0x01, DiKeyM = 0x32;   // DirectInput scan codes

void** diVtables[2]{};
DiGetDeviceStateFn diRealGetDeviceState[2]{};
DiGetDeviceDataFn diRealGetDeviceData[2]{};
std::array<std::atomic_bool, 256> diHeldWhileHidden{};
std::atomic<int> diGateStep{};
std::atomic<DWORD> diGateError{};
std::atomic<unsigned> diStateReads{}, diStateHidden{}, diDataCalls{}, diDataHidden{};

bool keyboardHiddenFromGame() {
    return menuVisibleForInput.load(std::memory_order_relaxed) ||
           textInputForInput.load(std::memory_order_relaxed);
}

int diSlotOf(void* device) {
    return *reinterpret_cast<void***>(device) == diVtables[1] ? 1 : 0;
}

bool diIsKeyboard(void* device) {
    DiDevCaps caps{};
    caps.size = sizeof(caps);
    const auto getCapabilities =
        reinterpret_cast<DiGetCapabilitiesFn>((*reinterpret_cast<void***>(device))[3]);
    return SUCCEEDED(getCapabilities(device, &caps)) &&
           (caps.devType & 0xFF) == DiDeviceTypeKeyboard;
}

HRESULT STDMETHODCALLTYPE diHookedGetDeviceState(void* device, DWORD size, LPVOID data) {
    const HRESULT result = diRealGetDeviceState[diSlotOf(device)](device, size, data);
    if (FAILED(result) || size != 256 || !data) return result;   // 256 bytes = keyboard state
    diStateReads.fetch_add(1, std::memory_order_relaxed);
    auto* keys = static_cast<BYTE*>(data);
    const bool hidden = keyboardHiddenFromGame();
    if (hidden) diStateHidden.fetch_add(1, std::memory_order_relaxed);
    for (std::size_t i = 0; i < 256; ++i) {
        const bool down = (keys[i] & 0x80) != 0;
        if (hidden) {
            if (down) diHeldWhileHidden[i].store(true, std::memory_order_relaxed);
            keys[i] = 0;
        } else if (diHeldWhileHidden[i].load(std::memory_order_relaxed)) {
            if (down) keys[i] = 0;
            else diHeldWhileHidden[i].store(false, std::memory_order_relaxed);
        }
    }
    if (blockPauseKeysForInput.load(std::memory_order_relaxed)) {
        keys[DiKeyEscape] = 0;
        keys[DiKeyM] = 0;
    }
    return result;
}

HRESULT STDMETHODCALLTYPE diHookedGetDeviceData(void* device, DWORD objectSize, void* data,
                                                DWORD* count, DWORD flags) {
    const HRESULT result =
        diRealGetDeviceData[diSlotOf(device)](device, objectSize, data, count, flags);
    if (FAILED(result) || !count) return result;
    diDataCalls.fetch_add(1, std::memory_order_relaxed);
    if (*count && keyboardHiddenFromGame() && diIsKeyboard(device)) {
        *count = 0;
        diDataHidden.fetch_add(1, std::memory_order_relaxed);
    }
    return result;
}

bool diPatchVtable(void** table, int slot) {
    if (table[9] == reinterpret_cast<void*>(&diHookedGetDeviceState)) return true;   // already ours
    DWORD oldProtect{};
    if (!VirtualProtect(&table[9], sizeof(void*) * 2, PAGE_READWRITE, &oldProtect)) return false;
    diRealGetDeviceState[slot] = reinterpret_cast<DiGetDeviceStateFn>(table[9]);
    diRealGetDeviceData[slot] = reinterpret_cast<DiGetDeviceDataFn>(table[10]);
    table[9] = reinterpret_cast<void*>(&diHookedGetDeviceState);
    table[10] = reinterpret_cast<void*>(&diHookedGetDeviceData);
    DWORD ignored{};
    VirtualProtect(&table[9], sizeof(void*) * 2, oldProtect, &ignored);
    return true;
}

void installDirectInputGate() {
    if (diGateState.load() != 0) return;
    using CreateFn = HRESULT(WINAPI*)(HINSTANCE, DWORD, const GUID&, void**, void*);
    using CreateDeviceFn = HRESULT(STDMETHODCALLTYPE*)(void*, const GUID&, void**, void*);
    using ReleaseFn = ULONG(STDMETHODCALLTYPE*)(void*);
    const auto fail = [](int step, DWORD error) {
        diGateStep.store(step, std::memory_order_relaxed);
        diGateError.store(error, std::memory_order_relaxed);
        diGateState.store(-1, std::memory_order_release);
    };
    HMODULE module = GetModuleHandleW(L"dinput8.dll");
    if (!module) module = LoadLibraryW(L"dinput8.dll");
    const auto create =
        module ? reinterpret_cast<CreateFn>(GetProcAddress(module, "DirectInput8Create")) : nullptr;
    if (!create) return fail(1, GetLastError());

    const GUID* interfaces[2] = {&DiIidDirectInput8A, &DiIidDirectInput8W};
    int patched = 0;
    DWORD lastError{};
    for (int slot = 0; slot < 2; ++slot) {
        void* input{};
        if (FAILED(create(GetModuleHandleW(nullptr), 0x0800, *interfaces[slot], &input, nullptr)) ||
            !input)
            continue;
        void* keyboard{};
        const auto createDevice =
            reinterpret_cast<CreateDeviceFn>((*reinterpret_cast<void***>(input))[3]);
        if (SUCCEEDED(createDevice(input, DiGuidSysKeyboard, &keyboard, nullptr)) && keyboard) {
            void** table = *reinterpret_cast<void***>(keyboard);
            diVtables[slot] = table;
            if (slot == 1 && table == diVtables[0]) {   // the A and W devices share one vtable
                diRealGetDeviceState[1] = diRealGetDeviceState[0];
                diRealGetDeviceData[1] = diRealGetDeviceData[0];
                ++patched;
            } else if (diPatchVtable(table, slot)) {
                ++patched;
            } else {
                lastError = GetLastError();
            }
            reinterpret_cast<ReleaseFn>((*reinterpret_cast<void***>(keyboard))[2])(keyboard);
        }
        reinterpret_cast<ReleaseFn>((*reinterpret_cast<void***>(input))[2])(input);
    }
    if (!patched) return fail(2, lastError);
    diGateState.store(1, std::memory_order_release);
}

void removeDirectInputGate() {
    if (diGateState.load() != 1) return;
    for (int slot = 0; slot < 2; ++slot) {
        void** table = diVtables[slot];
        if (!table || table[9] != reinterpret_cast<void*>(&diHookedGetDeviceState)) continue;
        DWORD oldProtect{};
        if (!VirtualProtect(&table[9], sizeof(void*) * 2, PAGE_READWRITE, &oldProtect)) continue;
        table[9] = reinterpret_cast<void*>(diRealGetDeviceState[slot]);
        table[10] = reinterpret_cast<void*>(diRealGetDeviceData[slot]);
        DWORD ignored{};
        VirtualProtect(&table[9], sizeof(void*) * 2, oldProtect, &ignored);
    }
    diGateState.store(0, std::memory_order_release);
}

DWORD updateMenuKeyboardHook() {
    HWND foreground = GetForegroundWindow();
    if (!foreground) return 0;
    DWORD process{};
    const DWORD thread = GetWindowThreadProcessId(foreground, &process);
    if (!thread || process != GetCurrentProcessId()) return 0;
    if (thread != menuKeyboardThread) {
        if (menuKeyboardHook) {
            if (!UnhookWindowsHookEx(menuKeyboardHook)) return GetLastError();
            menuKeyboardHook = nullptr;
        }
        if (menuMouseHook) {
            if (!UnhookWindowsHookEx(menuMouseHook)) return GetLastError();
            menuMouseHook = nullptr;
        }
        menuKeyboardThread = thread;
    }
    if (!pluginModule) return ERROR_MOD_NOT_FOUND;
    if (!menuKeyboardHook) {
        menuKeyboardHook = SetWindowsHookExW(WH_KEYBOARD, menuKeyboardProc, pluginModule, thread);
        if (!menuKeyboardHook) return GetLastError();
    }
    if (!menuMouseHook) {
        menuMouseHook = SetWindowsHookExW(WH_MOUSE, menuMouseProc, pluginModule, thread);
        if (!menuMouseHook) return GetLastError();
    }
    menuKeyboardThread = thread;
    return 0;
}

void scriptMain() {
    wchar_t image[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, image, static_cast<DWORD>(std::size(image)));
    if (!length || length >= std::size(image)) return;
    const std::filesystem::path path(image);
    const auto root = path.parent_path();
    if (!correctBuild(path)) {
        log(root / L"RDRCoop.log", "Unsupported executable version. Expected 1.0.42.49788435");
        return;
    }
    Gameplay game(root);
    DWORD lastHookError{};
    int lastLowLevelState{}, lastGateState{};
    bool loggedStateRead{}, loggedStateHidden{}, loggedDataCall{}, loggedDataHidden{}, loggedSwallow{};
    startLowLevelHook();
    installDirectInputGate();
    for (;;) {
        const DWORD hookError = updateMenuKeyboardHook();
        if (hookError != lastHookError) {
            if (hookError)
                log(root / L"RDRCoop.log", "Could not install menu input hook: %lu",
                    static_cast<unsigned long>(hookError));
            lastHookError = hookError;
        }
        const int lowLevelState = lowLevelHookState.load(std::memory_order_acquire);
        if (lowLevelState != lastLowLevelState) {
            lastLowLevelState = lowLevelState;
            if (lowLevelState > 0)
                log(root / L"RDRCoop.log", "Low-level keyboard hook installed");
            else
                log(root / L"RDRCoop.log", "Could not install low-level keyboard hook: %lu",
                    static_cast<unsigned long>(lowLevelHookError.load(std::memory_order_relaxed)));
        }
        const int gateState = diGateState.load(std::memory_order_acquire);
        if (gateState != lastGateState) {
            lastGateState = gateState;
            if (gateState > 0)
                log(root / L"RDRCoop.log", "DirectInput keyboard gate installed");
            else if (gateState < 0)
                log(root / L"RDRCoop.log", "DirectInput keyboard gate failed at step %d (error %lu)",
                    diGateStep.load(std::memory_order_relaxed),
                    static_cast<unsigned long>(diGateError.load(std::memory_order_relaxed)));
        }
        if (!loggedStateRead && diStateReads.load(std::memory_order_relaxed)) {
            loggedStateRead = true;
            log(root / L"RDRCoop.log", "DirectInput: the game reads the keyboard through GetDeviceState");
        }
        if (!loggedStateHidden && diStateHidden.load(std::memory_order_relaxed)) {
            loggedStateHidden = true;
            log(root / L"RDRCoop.log", "DirectInput: keyboard state hidden from the game (HUD or chat open)");
        }
        if (!loggedDataCall && diDataCalls.load(std::memory_order_relaxed)) {
            loggedDataCall = true;
            log(root / L"RDRCoop.log", "DirectInput: the game calls GetDeviceData");
        }
        if (!loggedDataHidden && diDataHidden.load(std::memory_order_relaxed)) {
            loggedDataHidden = true;
            log(root / L"RDRCoop.log", "DirectInput: buffered keyboard events dropped (HUD or chat open)");
        }
        if (!loggedSwallow) {
            const int swallowed = lowLevelFirstSwallowed.load(std::memory_order_relaxed);
            if (swallowed) {
                loggedSwallow = true;
                log(root / L"RDRCoop.log", "Low-level hook swallowed its first key (vk=%d)", swallowed);
            }
        }
        std::array<DWORD, pendingKeys.size()> keys{};
        std::size_t count{};
        {
            const std::lock_guard lock(keyMutex);
            count = queuedKeys;
            std::copy_n(pendingKeys.begin(), count, keys.begin());
            queuedKeys = 0;
        }
        game.frame({keys.data(), count}, GetTickCount64());
        WAIT(0);
    }
}
}

BOOL APIENTRY DllMain(HMODULE instance, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        pluginModule = instance;
        scriptRegister(instance, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH && !reserved) {
        if (menuKeyboardHook) UnhookWindowsHookEx(menuKeyboardHook);
        if (menuMouseHook) UnhookWindowsHookEx(menuMouseHook);
        stopLowLevelHook();
        removeDirectInputGate();
        scriptUnregister(instance);
    }
    return TRUE;
}



