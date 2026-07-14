int sign(int x) {

    return (x >> 31) | (!!x);
}

int anyEvenBit(int x) {

  int mask = 0x55 | (0x55 << 8);
  mask = mask | (mask << 16);
  return !!(x & mask);
}

int minusOne(void) {

  return ~0;
}

int bitMask(int highbit, int lowbit) {

  int allOnes = ~0;
  int notHigh = ~((allOnes << highbit) << 1);
  int low = allOnes << lowbit;
  return low & notHigh;
}

int getByte(int x, int n) {

  return (x >> (n << 3)) & 0xFF;
}

int absVal(int x) {

  int mask = x >> 31;
  return (x ^ mask) + (mask & 1);
}

int bitCount(int x) {

  int mask1 = 0x55 | (0x55 << 8);
  int mask2 = 0x33 | (0x33 << 8);
  int mask3 = 0x0f | (0x0f << 8);
  int mask4 = 0xff | (0xff << 16);
  int mask5 = 0xff | (0xff << 8);

  mask1 = mask1 | (mask1 << 16); 
  mask2 = mask2 | (mask2 << 16); 
  mask3 = mask3 | (mask3 << 16); 

  x = (x & mask1) + ((x >> 1) & mask1);
  x = (x & mask2) + ((x >> 2) & mask2);
  x = (x & mask3) + ((x >> 4) & mask3);
  x = (x & mask4) + ((x >> 8) & mask4);
  x = (x & mask5) + ((x >> 16) & mask5);
  return x;
}

int byteSwap(int x, int n, int m) {

  int nb = n << 3;
  int mb = m << 3;
  int byteN = (x >> nb) & 0xFF;
  int byteM = (x >> mb) & 0xFF;
  int clearMask = ~((0xFF << nb) | (0xFF << mb));
  return (x & clearMask) | (byteN << mb) | (byteM << nb);
}

int bang(int x) {

  return (~((x | (~x + 1)) >> 31)) & 1;
}

int tmin(void) {

  return 1 << 31;
}

int isLessOrEqual(int x, int y) {

  int signX = (x >> 31) & 1;
  int signY = (y >> 31) & 1;
  int diffSign = signX ^ signY;
  int sub = y + (~x + 1);       
  int subNonNeg = !((sub >> 31) & 1);
  return (diffSign & signX) | ((!diffSign) & subNonNeg);
}

int divpwr2(int x, int n) {

  int sign = x >> 31;
  int bias = sign & ((1 << n) + (~0));
  return (x + bias) >> n;
}

int negate(int x) {

  return ~x + 1;
}

int greatestBitPos(int x) {

  int y = x | (x >> 1);
  int tmin, isNeg, negMask;
  y = y | (y >> 2);
  y = y | (y >> 4);
  y = y | (y >> 8);
  y = y | (y >> 16);
  y = y & ~(y >> 1);

  tmin = 1 << 31;
  isNeg = (x >> 31) & 1;      
  negMask = ~isNeg + 1;       
  return (negMask & tmin) | (~negMask & y);
}

int isPositive(int x) {

  int signBit = (x >> 31) & 1;
  return (!signBit) & (!!x);
}
