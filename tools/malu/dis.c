// dis FILE [gpu_id] : disassemble a raw ir3 binary with Mesa's isaspec decoder, no error limit
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "compiler/isaspec/isaspec.h"
void ir3_isa_disasm(void *bin, int sz, FILE *out, const struct isa_decode_options *options);
int main(int c,char**v){FILE*f=fopen(v[1],"rb");if(!f)return 1;fseek(f,0,2);long n=ftell(f);rewind(f);void*b=malloc(n);fread(b,1,n,f);
 struct isa_decode_options o={0}; o.gpu_id=c>2?atoi(v[2]):840; o.show_errors=true; o.max_errors=0; o.branch_labels=true;
 ir3_isa_disasm(b,(int)n,stdout,&o);return 0;}
