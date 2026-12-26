#include "Beam.h"
#include <cmath>
#include <cctype>

/**
 * Calculates the bending moment using the expressions from the supplied
 * console application. Distances are converted from millimetres to metres
 * where they multiply forces. The self-weight line load is derived from the
 * rectangular section area and material unit weight.
 */
double Beam::moment(int position) const
{
    const double selfWeightLine = -selfWeight * depth * 1e-3 * width * 1e-3;
    const double pointLoad = -p_load;
    const double distributedLoad = -w_load;
    const double beamLengthM = length * 1e-3;
    const double xM = position * 1e-3;
    const double totalReaction =
        (1.6 * pointLoad * (length - p_location) * 1e-3
         + (1.6 * distributedLoad + 1.2 * selfWeightLine)
           * beamLengthM * beamLengthM / 2.0) / beamLengthM;
    const double loadMoment = (position < p_location)
        ? 0.0
        : 1.6 * pointLoad * (position - length / 2.0) * 1e-3;
    const double distributedMoment =
        (1.6 * distributedLoad + 1.2 * selfWeightLine) * xM * xM / 2.0;

    if (std::tolower(static_cast<unsigned char>(supportType)) == 'f') {
        // Fixed-end moments from the original implementation.
        const double freeMoment =
            -(1.6 * distributedLoad + 1.2 * selfWeightLine)
            * beamLengthM * beamLengthM / 12.0;
        const double leftPointMoment =
            -1.6 * pointLoad * p_location * 1e-3
            * std::pow((length - p_location) * 1e-3, 2)
            / std::pow(beamLengthM, 2);
        const double rightPointMoment =
            -1.6 * pointLoad * std::pow(p_location * 1e-3, 2)
            * (length - p_location) * 1e-3 / std::pow(beamLengthM, 2);
        if (position < p_location) {
            // Preserve the below-load branch as written in the original app.
            const double fixedMomentSlope =
                (rightPointMoment - leftPointMoment) * position * 1e-3
                / length * 1e-3;
            return -freeMoment - leftPointMoment - fixedMomentSlope
                 - totalReaction * xM + distributedMoment;
        }
        const double fixedMomentSlope =
            (rightPointMoment - leftPointMoment) * xM / beamLengthM;
        return -freeMoment - leftPointMoment - fixedMomentSlope
             - totalReaction * xM + loadMoment + distributedMoment;
    }

    // Simply supported case.
    return -totalReaction * xM + loadMoment + distributedMoment;
}

/**
 * Calculates the shear force at a location in millimetres (kN), retaining
 * the simply supported and fixed-support expressions from the console app.
 */
double Beam::shear(int position) const
{
    const double selfWeightLine = selfWeight * depth * 1e-3 * width * 1e-3;
    const double pointLoad = -p_load;
    const double distributedLoad = -w_load;
    const double beamLengthM = length * 1e-3;
    const double xM = position * 1e-3;
    const double totalReaction =
        (1.6 * pointLoad * (length - p_location) * 1e-3
         + (1.6 * distributedLoad + 1.2 * selfWeightLine)
           * beamLengthM * beamLengthM / 2.0) / beamLengthM;
    const double factoredLineLoad = 1.6 * distributedLoad + 1.2 * selfWeightLine;

    if (std::tolower(static_cast<unsigned char>(supportType)) == 'f') {
        const double fixedPointReaction =
            1.6 * pointLoad * std::pow((length - p_location) * 1e-3, 2)
            * (3 * p_location * 1e-3 + (length - p_location) * 1e-3)
            / std::pow(beamLengthM, 3);
        return (position < p_location ? 1.0 : -1.0) * fixedPointReaction
             + factoredLineLoad * (beamLengthM / 2.0 - xM);
    }

    // Simply supported reaction less the loads accumulated up to this point.
    return totalReaction - (position < p_location ? 0.0 : 1.6 * pointLoad)
         - factoredLineLoad * xM;
}

/**
 * Returns the torsional moment on either side of the applied torsion location.
 * The original app applies the 1.6 factor and splits the action equally.
 */
double Beam::torque(int position) const
{
    return position < t_location ? -0.8 * torsion : 0.8 * torsion;
}

