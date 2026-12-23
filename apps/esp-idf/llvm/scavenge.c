typedef unsigned long long u64;
__attribute__((packed)) struct U { u64 v; };
struct __attribute__((packed)) S { u64 a,b,c,d,e,f; };
extern int rel(u64,u64,u64,_Bool);
extern _Bool lat(void);
int f(u64 p){ _Bool l=lat(); while(p){ struct S*s=(struct S*)(unsigned)p; u64 n=s->a; rel(p,s->b,s->f,l); p=n;} return 0; }
