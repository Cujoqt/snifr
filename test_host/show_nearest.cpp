#include <cstdio>
#include <cstdlib>
#include <vector>
#include "cameras.h"
using namespace snifr;
int main(int, char** a) {
  FILE* f = fopen(a[1], "rb"); std::vector<uint8_t> b(8 << 20); b.resize(fread(b.data(), 1, b.size(), f)); fclose(f);
  CameraList l; if (!l.load(b.data(), b.size())) { puts("not a list"); return 1; }
  printf("%d cameras, %u\n", l.count(), l.date()); Near n[10]; int total, k = l.nearest(atof(a[2]), atof(a[3]), NEARBY_M, n, 10, total);
  for (int i = 0; i < k; i++) printf("%.0f m %s kind %d faces %d\n", n[i].meters, compassWord(n[i].bearing), (int)n[i].kind, n[i].faces);
}
