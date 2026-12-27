#ifndef MATH32_H
#define MATH32_H
#define M_E 2.7182818284590452354
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_SQRT2 1.41421356237309504880
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
#define isnormal(x) __builtin_isnormal(x)
#define signbit(x) __builtin_signbit(x)
#define F1(n) double n(double); float n##f(float)
#define F2(n) double n(double, double); float n##f(float, float)
F1(sin); F1(cos); F1(tan); F1(asin); F1(acos); F1(atan); F1(sinh); F1(cosh); F1(tanh);
F1(exp); F1(exp2); F1(log); F1(log2); F1(log10); F1(sqrt); F1(cbrt); F1(fabs);
F1(floor); F1(ceil); F1(round); F1(trunc); F1(rint); F1(nearbyint);
F2(atan2); F2(pow); F2(fmod); F2(hypot); F2(fmin); F2(fmax); F2(copysign);
#undef F1
#undef F2
long lround(double);
long lroundf(float);
long lrint(double);
long lrintf(float);
double ldexp(double, int);
float ldexpf(float, int);
double frexp(double, int*);
float frexpf(float, int*);
double modf(double, double*);
float modff(float, float*);
#endif
