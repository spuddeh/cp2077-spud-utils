// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: World speed: ads, neon, videos, plant wind and traffic follow the game speed.
// Mod Version: 0.1.0
// Credits: none
// ======================================================================================

module SpudUtils

native func SpudUtils_WorldSpeedFollow(mod: String) -> Bool;
native func SpudUtils_WorldSpeedRelease(mod: String) -> Bool;
native func SpudUtils_WorldSpeedRequestCount() -> Int32;
native func SpudUtils_WorldSpeedRequest(index: Int32) -> String;
native func SpudUtils_WorldSpeedPart(part: Int32) -> Bool;
native func SpudUtils_WorldSpeedCurrent() -> Float;

public abstract class WorldSpeed {
  /// Makes the world follow the game speed until this mod calls Release. False when the request is refused.
  public static func Follow(mod: String) -> Bool {
    return SpudUtils_WorldSpeedFollow(mod);
  }

  /// Ends this mod's request. False when it held none.
  public static func Release(mod: String) -> Bool {
    return SpudUtils_WorldSpeedRelease(mod);
  }

  /// True while any mod holds a request.
  public static func IsFollowing() -> Bool {
    return SpudUtils_WorldSpeedRequestCount() > 0;
  }

  /// The mods holding a request, oldest first.
  public static func Requests() -> array<String> {
    let mods: array<String>;
    let count = SpudUtils_WorldSpeedRequestCount();
    let i = 0;
    while i < count {
      ArrayPush(mods, SpudUtils_WorldSpeedRequest(i));
      i += 1;
    }
    return mods;
  }

  /// The game speed every mod's time dilation adds up to: 0 is stopped, 1 is normal, 10 is the most.
  public static func Current() -> Float {
    return SpudUtils_WorldSpeedCurrent();
  }

  /// True when every part works on the running game version.
  public static func IsAvailable() -> Bool {
    let missing = WorldSpeed.Missing();
    return ArraySize(missing) == 0;
  }

  /// The parts that do not work on the running game version: Screens, Materials, Videos, Traffic.
  public static func Missing() -> array<String> {
    let missing: array<String>;
    if !SpudUtils_WorldSpeedPart(0) { ArrayPush(missing, "Screens"); }
    if !SpudUtils_WorldSpeedPart(1) { ArrayPush(missing, "Materials"); }
    if !SpudUtils_WorldSpeedPart(2) { ArrayPush(missing, "Videos"); }
    if !SpudUtils_WorldSpeedPart(3) { ArrayPush(missing, "Traffic"); }
    return missing;
  }
}
