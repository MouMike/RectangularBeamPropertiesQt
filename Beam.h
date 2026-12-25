#ifndef BEAM_H
#define BEAM_H

/**
 * Input values and section-result calculations for a rectangular beam.
 *
 * Units used by the UI and calculation routines:
 *   depth, width, length, and load locations: millimetres
 *   point load: kN; distributed load: kN/m; torsion: kNm
 *   self weight: kN/m^3
 *
 * The sign convention follows the original console program: positive vertical
 * loads are drawn downward in the UI. The equations preserve the original
 * program's load factors and support-case calculations.
 */
class Beam {
public:
    int depth = 0;       ///< Rectangular section depth (mm).
    int width = 0;       ///< Rectangular section width (mm).
    int length = 0;      ///< Overall beam length (mm).
    int p_location = 0;  ///< Point-load position measured from the left (mm).
    int t_location = 0;  ///< Torsion position measured from the left (mm).
    double p_load = 0;   ///< Concentrated vertical load (kN).
    double w_load = 0;   ///< Uniformly distributed vertical load (kN/m).
    double torsion = 0;  ///< Applied torsional moment (kNm).
    double selfWeight = 0; ///< Material unit weight (kN/m^3).
    char supportType = 's'; ///< 's' for simply supported, 'f' for fixed.

    /** Return bending moment at a location in millimetres (kNm). */
    double moment(int position) const;

    /** Return shear force at a location in millimetres (kN). */
    double shear(int position) const;

    /** Return torsional moment at a location in millimetres (kNm). */
    double torque(int position) const;
};

#endif // BEAM_H
