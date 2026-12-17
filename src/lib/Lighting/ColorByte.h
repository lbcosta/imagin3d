#ifndef IMAGIN3D_COLORBYTE_H
#define IMAGIN3D_COLORBYTE_H

// Converts one colour component to a byte: the component is limited to 1 from
// above, multiplied by 255 and the fraction is cut off (not rounded).
// No lower limit and no NaN handling.
unsigned char ColorComponentToByte(double component);

#endif
