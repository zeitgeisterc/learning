#pragma once
//
// Geodetic helpers for pointing the gimbal at a GPS target.
//

namespace rs3 {

struct GpsPosition {
    double latitudeDeg = 0.0;
    double longitudeDeg = 0.0;
    double altitudeM = 0.0;  // optional, used for the pitch (elevation) angle
};

namespace geo {

// Wraps an angle to (-180, 180] degrees.
double wrapTo180(double deg);

// Wraps an angle to [0, 360) degrees.
double wrapTo360(double deg);

// Initial great-circle bearing from `from` to `to`, degrees clockwise
// from true north, in [0, 360).
double initialBearingDeg(const GpsPosition& from, const GpsPosition& to);

// Great-circle ground distance in meters (haversine, spherical Earth).
double groundDistanceM(const GpsPosition& from, const GpsPosition& to);

// Elevation angle in degrees from `from` up/down to `to`, using the
// altitude difference over the ground distance. 0 when both points are
// at the same place.
double elevationDeg(const GpsPosition& from, const GpsPosition& to);

}  // namespace geo
}  // namespace rs3
