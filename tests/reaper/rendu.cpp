#include NOIZE_H
#include <cstdio>
#include <cstdlib>
#include <string>
#include <map>
int main(int c,char**v){ // in.f32(stereo) out oct p c s [k=v]
 noize::Engine e; std::map<std::string,double*> tk{{"jit",&e.tune.jitMs},{"tau",&e.tune.jitTau},{"t2",&e.tune.jitTau2},{"st",&e.tune.jitStep},{"dl",&e.tune.delayMs},{"a1",&e.tune.aa1},{"a2",&e.tune.aa2},{"ld",&e.tune.lfoMs},{"lf",&e.tune.lfoFall},{"wd",&e.tune.wetDb},{"hp",&e.tune.hpHz},{"fs",&e.tune.fbSoft},{"fm",&e.tune.fbMs},{"fg",&e.tune.fbMax}}; int seed=1;
 for(int i=7;i<c;i++){std::string s=v[i];auto q=s.find('=');if(s.substr(0,q)=="seed")seed=atoi(s.c_str()+q+1);else *tk.at(s.substr(0,q))=atof(s.c_str()+q+1);}
 noize::Params p;p.octave=atoi(v[3]);p.panic=atof(v[4]);p.chaos=atof(v[5]);p.speed=atof(v[6]);
 FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f)/8;rewind(f);std::vector<float>z(2*n),l(n),r(n);if(fread(z.data(),8,n,f)!=(size_t)n)return 1;fclose(f);for(long i=0;i<n;i++)l[i]=z[2*i],r[i]=z[2*i+1];
 e.prepare(48000,seed);for(long i=0;i<n;i+=256){float*q[2]{&l[i],&r[i]};e.process(q,2,(int)std::min(256L,n-i),p);}
 for(long i=0;i<n;i++)z[2*i]=l[i],z[2*i+1]=r[i];f=fopen(v[2],"wb");fwrite(z.data(),8,n,f);fclose(f);}
