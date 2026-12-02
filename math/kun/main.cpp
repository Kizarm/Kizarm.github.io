/** Celé je to celkem volovina, algoritmus počítá jak může
 * kůň proskákat celou šachovnici aniž by se ocitl dvakrát
 * na stejném poli.
 * Sice by šlo dát výsledek jako text přímo do index.html
 * a nepatlat se s webassembly, ale je vidět, že to není až
 * tak složité.
 * */
#if __wasm__
typedef __SIZE_TYPE__ size_t;
extern "C" {
// "imports" odpovídá importObject.imports v JS
#define IMPORT(name) __attribute__((import_module("imports"),import_name(#name))) name
#define EXPORT(name) __attribute__((used, export_name(#name))) name
  extern void __wasm_call_ctors();
  extern void * memset(void * s, int c, size_t n);
  extern void EXPORT(init)     (const int len);
  extern void IMPORT(PrintOut) (const char * ptr, const int len);
#define printf(...)
};
#else
#include <stdio.h>
static void PrintOut (const char * ptr, const int len) {
  fprintf(stdout, "%s", ptr);
}
#endif
class Printer {
  static constexpr int max = 0x1000, base = 10;
  char buffer [max] {0};
  struct Index {
    int data;
    int operator++ (int) { if (data >= max - 1) return data;
                           else { int tmp = data; data++; return tmp; }}
  } end;
public:
  explicit Printer () noexcept : end{0} {}
  Printer & operator<< (const char * txt) {
    for (int n=0;;n++) {
      const char c = txt [n];
      if (c == '\0') break;
      buffer[end++] = c;
    }
    return * this;
  }
  Printer & operator<< (const int num) {
    if (num < 0) {
      buffer[end++] = '-';
      to_dec_r (-num);
    } else
      to_dec_r (+num);
    return * this;
  }
  void out () { buffer[end.data] = '\0';
    PrintOut (buffer, end.data);
    end.data = 0; }
protected:
  void to_dec_r (const int num) {
    const int p = num / base;
    const int q = num % base;
    if (p) to_dec_r (p);
    buffer[end++] = q < 10 ? '0' + q : 'a' + (q - 10);
  }
};
struct Point {
  int x,y;
  Point operator+ (const Point & o) const {
    Point r {0,0};
    r.x = x + o.x; r.y = y + o.y;
    return r;
  }
  Point & operator= (const Point & o) {
    x = o.x; y = o.y;
    return * this;
  }
};
static constexpr int DIM = 8, NJP = 8;
static constexpr const Point possibble [] {
  {+1, +2}, {+2, +1},
  {+1, -2}, {+2, -1},
  {-1, +2}, {-2, +1},
  {-1, -2}, {-2, -1},
};
class Matrix;
class Jump {
  int   count;
  Point dst [NJP];
public:
  explicit Jump () noexcept : count(0) { for (int n=0; n<NJP; n++) dst [n] = Point {-1,-1}; }
  Point & operator[] (const int n) { return dst[n]; }
  int step (const Matrix & m, const Point & pos);
  class iterator {
    typedef Point T;
    const T * ptr;
    public:
      iterator(const T * _ptr) : ptr (_ptr) {}
      iterator  operator++ ()                             { ++ptr;   return * this;    }
      bool      operator!= (const iterator & other) const { return   ptr != other.ptr; }
      const T & operator*  ()                       const { return * ptr;              }
  };
  iterator begin () const { return iterator (dst        ); }
  iterator end   () const { return iterator (dst + count); }
};
class Matrix {
  static constexpr const char * row = "1234567890";
  static constexpr const char * col = "ABCDEFGHIJ";
  Printer & out;
  Point     position;
  int       data [DIM][DIM];
protected:
  int & operator [] (const Point & p) { return data [p.x][p.y]; }
  void print () const {                     // vypiš obsazení všech polí
    int t = 0;
#if __wasm__
    for (int i=0; i<DIM; i++) {
      out << "  <tr>";
      for (int j=0; j<DIM; j++) {
        out << "<td class=\"" << ((t++ & 1) ? "dx" : "dy") << "\"" << " id=\"S" << data [i][j] << "\"" << ">" << data[i][j] << "</td>";
      }
      out << "</tr>\n"; { if ((DIM & 1) == 0) t++; }
    }
#else
    for (int i=0; i<DIM; i++) {
      for (int j=0; j<DIM; j++) {
        const int mc = 64; char tmp [mc];
        snprintf(tmp, mc, "%s%2d", ((t++ & 1) ? "\033[44m" : "\033[41m"), data[i][j]);
        out << tmp;
      }
      out << "\033[0m\n"; { if ((DIM & 1) == 0) t++; }
    }
#endif
    out.out();
  }
  void endpos (int & o) {
    Jump next;
    const int end = next.step(*this, position);   // konečný krok je asi možný
    if (end > 0) {                                // pokud ano, proveď ho
      const Point p = next[0];
      printf("end         -> [%d,%d] %c%c\n\n", p.x, p.y, col [p.y], row [p.x]);
      operator[] (p) = ++o;
    }
  }
public:
  explicit Matrix (Printer & prt) noexcept : out(prt), position {0,0} {
    for (int i=0; i<DIM; i++) {
      for (int j=0; j<DIM; j++) data [i][j] = 0;
    }
    operator[](position) = 1;
    printf("start at pos   [%d,%d] %c%c\n", position.x,       position.y,
                                       col [position.y], row [position.x]);
  }
  int at (const Point & p) const { return data [p.x][p.y]; }
  void pass () {
    int o = at (position);
    for (;;) {
      int   m = DIM;
      Point n {0, 0};
      Jump next;
      next.step (*this, position);
      for (const Point & p: next) {         // možné další kroky
        Jump predict;                       // z nich vyber ten, 
        const int w = predict.step (*this, p); 
        if (w < m) {                        // ze kterého je nejméně možností jít dál
          m = w; n = p;
        }
      }
      if (!m) break;                        // nejsou další možnosti
      printf("%2d.skok (%d) -> [%d,%d] %c%c\n", o, m, n.x, n.y, col [n.y], row [n.x]);
      o++; position = n;
      operator[] (position) = o;            // označ jako použitý
    }
    endpos(o);                              // konečný krok
    print ();                               // výpis
  }
};
int Jump::step(const Matrix& m, const Point& pos) {
  for (const auto & p: possibble) {
    const Point n = pos + p;
    if (n.x < 0)    continue;
    if (n.y < 0)    continue;
    if (n.x >= DIM) continue;
    if (n.y >= DIM) continue;
    if (m.at(n))    continue;
    dst[count++] = n;
  }
  return count;
}
#if __wasm__
void init (const int) {
  __wasm_call_ctors();    // zde v zásadě zbytečné
  Printer out;            // třídy na stacku činí modul mnohem menším
  Matrix  matrix (out);
  matrix.pass();
}
void * memset(void * s, int c, size_t n) {
  unsigned char * src = (unsigned char*) s;
  for (size_t i=0; i<n; i++) src [n] = c;
  return s;
}
#else
static Printer out;
static Matrix  matrix (out);
int main () {
  matrix.pass();
  return 0;
}
#endif

