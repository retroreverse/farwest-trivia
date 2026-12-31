/* FW_RND.H: random numbers. */
#ifndef FW_RND_H
#define FW_RND_H

class FW_Rnd {
public:
     LONG seed[2];                  /*   not used with the RTL's rand()    */

     FW_Rnd();
     FW_Rnd(USHORT start);
     INT next();
     ~FW_Rnd();
};

#endif
