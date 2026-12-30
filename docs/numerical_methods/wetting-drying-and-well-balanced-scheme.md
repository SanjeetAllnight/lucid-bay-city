# Still water and dry cells

The starter displaced a level 1.2 m surface by up to 0.058458 m in one second
on a 10 × 10 bed with elevations linspace(0,1,100) in row order and 1 m cells.

Use hydrostatic reconstruction (Audusse et al., 2004, A Fast and Stable
Well-Balanced Scheme with Hydrostatic Reconstruction for Shallow Water Flows).
At each face subtract the higher bed from each surface, flooring reconstructed
depths at zero. Use cell velocities with these depths in a Rusanov flux.
Add g/2 times the difference between original and reconstructed squared
depths to each side's normal momentum flux. At rest each cell then sees
its own pressure at both faces. Reflect normal momentum at the walls.

Use the sum of directional wave rates for the time step, damp momentum
semi-implicitly with Manning friction and suppress momentum below the dry
threshold while retaining mass. Reject significant negative depth and log
roundoff repairs. Test resting water including shorelines, rainfall,
dry-front propagation and volume closure. These checks do not establish
field accuracy or guarantee convergence at wetting fronts.
