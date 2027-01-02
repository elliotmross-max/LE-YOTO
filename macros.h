// The eight Variations knobs: macros applied to the sound being played.
// They act on the voice itself, so they are audible whatever the matrix routes.
static const char *macroNames[]={"Shape","Dark","Focus","Contour","Pulse","Stack","Grit","Space"};
typedef struct{float low,band;} Svf;
// Trapezoidal state variable filter: returns low and band outputs.
static inline void svf(Svf*f,float in,float g,float damp,float*low,float*band){
 float b=(f->band+g*(in-f->low))/(1+g*(g+damp)),l=f->low+g*b;
 f->band=2*b-f->band;f->low=2*l-f->low;*low=l;*band=b;
}
