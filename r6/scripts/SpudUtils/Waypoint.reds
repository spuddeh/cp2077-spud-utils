// ======================================================================================
// Mod Name: SpudUtils
// Author: Spuddeh
// Description: Waypoint: makes a map pin the tracked waypoint, with its GPS route.
// Mod Version: 0.2.0
// Credits: none
// ======================================================================================

module SpudUtils

native func SpudUtils_WaypointTrack(system: ref<MappinSystem>, id: NewMappinID) -> Bool;
native func SpudUtils_WaypointAvailable() -> Bool;

public abstract class Waypoint {
  /// Makes a registered map pin the tracked waypoint, with its GPS route. False when the request is refused.
  public static func Track(id: NewMappinID) -> Bool {
    return SpudUtils_WaypointTrack(GameInstance.GetMappinSystem(GetGameInstance()), id);
  }

  /// True when Track works on the running game version.
  public static func IsAvailable() -> Bool {
    return SpudUtils_WaypointAvailable();
  }
}
