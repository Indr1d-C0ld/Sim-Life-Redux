# Le funzioni matematiche del mondo

Lo stesso seme deve dare lo stesso mondo su ogni computer. Con le funzioni di sistema non succede: `exp`, `log`, `sinf` danno a volte un'ultima cifra diversa su un altro sistema, e in glibc anche su un altro processore, secondo che abbia o no le istruzioni FMA. Per questo il nucleo usa le copie che stanno qui, attraverso `eco/matematica.hpp`.

- **Origine:** glibc 2.41, `sysdeps/ieee754/flt-32` e `sysdeps/ieee754/dbl-64`. I file di `flt-32/` e `dbl-64/` sono copiati **senza modifiche**: `expf`, `powf`, `sinf`, `cosf`, `sincosf`, `logf`, `log2f`, `hypotf`, `tanhf`, `exp`, `log` e le loro tabelle.
- **`shim/`:** intestazioni scritte per questo progetto al posto di quelle interne di glibc. Danno alle funzioni un nome proprio (`eco_expf`…), così non toccano quelle di sistema, e le compilano senza FMA. Contengono anche `eco_fmaf`, che arrotonda una volta sola anche dove quello della libreria di sistema non lo fa.
- **Licenza:** LGPL-2.1 o successiva (`COPYING.LIB`), compatibile con la GPL-3.0 del gioco. `s_tanhf.c` viene dal progetto CORE-MATH, con licenza MIT riportata nel file.

La prova `le funzioni matematiche danno le stesse cifre su ogni sistema e processore` ne controlla l'impronta.
