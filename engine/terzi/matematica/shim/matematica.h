/* Strato minimo per compilare fuori da glibc le funzioni matematiche di glibc 2.41 in ../flt-32 e ../dbl-64, copiate senza modifiche.
   Incluso a forza in ognuna. Rimpiazza le macro interne di glibc con definizioni equivalenti e senza FMA: non tocca i calcoli. */
#ifndef ECOTONO_MATEMATICA_H
#define ECOTONO_MATEMATICA_H
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define attribute_hidden
#define SECTION
#define NOINLINE __attribute__((__noinline__))
#undef __glibc_likely
#undef __glibc_unlikely
#define __glibc_likely(c) __builtin_expect((c), 1)
#define __glibc_unlikely(c) __builtin_expect((c), 0)
#undef __set_errno
#define __set_errno(e) (errno = (e))
#ifndef __always_inline
#define __always_inline __inline __attribute__((__always_inline__))
#endif
#define libm_hidden_proto(name)
#define libm_hidden_def(name)
#define hidden_proto(name)
#define hidden_def(name)
#undef strong_alias
#undef weak_alias
#define strong_alias(a, b)
#define weak_alias(a, b)
#define versioned_symbol(lib, a, b, v)
#define compat_symbol(lib, a, b, v)
#define libm_alias_float(da, a)
#define libm_alias_float_other(da, a)
#define libm_alias_double(da, a)
#define libm_alias_double_other(da, a)
#define libm_alias_finite(da, a)
#define ROUNDEVEN_INTRINSICS 0
#define HIGH_ORDER_BIT_IS_SET_FOR_SNAN 0
#define LIBM_SVID_COMPAT 0
#define math_narrow_eval(x) (x)
#define math_opt_barrier(x) ({ volatile __typeof(x) barriera_ = (x); barriera_; })
#define math_force_eval(x) ({ volatile __typeof(x) barriera_ = (x); (void)barriera_; })
#undef issignaling
#define issignaling(x) 0
/* I nomi di queste copie: non toccano quelli della libreria di sistema */
#define __expf eco_expf
#define __powf eco_powf
#define __sinf eco_sinf
#define __cosf eco_cosf
#define __sincosf eco_sincosf
#define __logf eco_logf
#define __log2f eco_log2f
#define __hypotf eco_hypotf
#define __tanhf eco_tanhf
#define __exp eco_exp
#define __log eco_log
#define __exp1 eco_exp1
#define __math_oflowf eco_math_oflowf
#define __math_uflowf eco_math_uflowf
#define __math_may_uflowf eco_math_may_uflowf
#define __math_divzerof eco_math_divzerof
#define __math_invalidf eco_math_invalidf
#define __math_edomf eco_math_edomf
#define __math_oflow eco_math_oflow
#define __math_uflow eco_math_uflow
#define __math_may_uflow eco_math_may_uflow
#define __math_divzero eco_math_divzero
#define __math_invalid eco_math_invalid
#define __math_edom eco_math_edom
#define __math_check_oflow eco_math_check_oflow
#define __math_check_uflow eco_math_check_uflow
#define __exp2f_data eco_exp2f_data
#define __powf_log2_data eco_powf_log2_data
#define __logf_data eco_logf_data
#define __log2f_data eco_log2f_data
#define __sincosf_table eco_sincosf_table
#define __inv_pio4 eco_inv_pio4
#define __exp_data eco_exp_data
#define __log_data eco_log_data
/* x·y + z arrotondato una volta sola, come fmaf: il prodotto di due float sta esatto in un double, la somma si arrotonda al dispari e poi a float.
   Scritto qui perché quello di alcune librerie per Windows arrotonda due volte */
static inline float eco_fmaf(float x, float y, float z) {
  const double p = (double)x * (double)y, s = p + (double)z, b = s - p, resto = (p - (s - b)) + ((double)z - b);
  uint64_t q; double r = s; memcpy(&q, &s, sizeof q);
  if (resto != 0 && !(q & 1)) { q += ((resto > 0) == (s > 0)) ? 1 : (uint64_t)-1; memcpy(&r, &q, sizeof r); }
  return (float)r;
}
#define fmaf eco_fmaf
#endif
