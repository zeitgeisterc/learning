#include "rs3/geo.h"

#include <cmath>

namespace rs3 {
namespace geo {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kEarthRadiusM = 6371000.0;
double toRad(double deg) { return deg * kPi / 180.0; }
double toDeg(double rad) { return rad * 180.0 / kPi; }
}  // namespace

double wrapTo180(double deg) {
    deg = std::fmod(deg + 180.0, 360.0);
    if (deg <= 0.0) deg += 360.0;
    return deg - 180.0;
}

double wrapTo360(double deg) {
    deg = std::fmod(deg, 360.0);
    if (deg < 0.0) deg += 360.0;
    return deg;
}

double initialBearingDeg(const GpsPosition& from, const GpsPosition& to) {
    const double lat1 = toRad(from.latitudeDeg);
    const double lat2 = toRad(to.latitudeDeg);
    const double dLon = toRad(to.longitudeDeg - from.longitudeDeg);

    const double y = std::sin(dLon) * std::cos(lat2);
    const double x = std::cos(lat1) * std::sin(lat2) -
                     std::sin(lat1) * std::cos(lat2) * std::cos(dLon);
    return wrapTo360(toDeg(std::atan2(y, x)));
}

double groundDistanceM(const GpsPosition& from, const GpsPosition& to) {
    const double lat1 = toRad(from.latitudeDeg);
    const double lat2 = toRad(to.latitudeDeg);
    const double dLat = lat2 - lat1;
    const double dLon = toRad(to.longitudeDeg - from.longitudeDeg);

    const double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                     std::cos(lat1) * std::cos(lat2) *
                         std::sin(dLon / 2) * std::sin(dLon / 2);
    return 2.0 * kEarthRadiusM * std::asin(std::min(1.0, std::sqrt(a)));
}

double elevationDeg(const GpsPosition& from, const GpsPosition& to) {
    const double dist = groundDistanceM(from, to);
    const double dAlt = to.altitudeM - from.altitudeM;
    if (dist < 1e-6 && std::fabs(dAlt) < 1e-6) return 0.0;
    return toDeg(std::atan2(dAlt, dist));
}

}  // namespace geo
}  // namespace rs3
