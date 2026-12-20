#pragma once
/*
 * Minimal C++ standard library subset for the PS1 port.
 * (The PSn00bSDK toolchain ships no libstdc++; this provides just enough of
 * std::vector / std::string / std::map / std::sort / std::ifstream for the
 * game code, without exceptions or RTTI.)
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ------------------------- C library helpers ------------------------- */
/* PSn00bSDK's libc has no libm and no atoi/atof, so provide them here. */
static inline int atoi(const char* s) {
    if (!s) return 0;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    int sign = 1;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    int v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return v * sign;
}
static inline float atof(const char* s) {
    if (!s) return 0.0f;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    int sign = 1;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    float v = 0.0f;
    while (*s >= '0' && *s <= '9') { v = v * 10.0f + (float)(*s - '0'); s++; }
    if (*s == '.') {
        s++; float f = 0.1f;
        while (*s >= '0' && *s <= '9') { v += (float)(*s - '0') * f; f *= 0.1f; s++; }
    }
    return v * (float)sign;
}
static inline float psx_floorf(float x) { int i = (int)x; if (x < 0.0f && (float)i != x) i--; return (float)i; }
static inline float psx_ceilf(float x) { int i = (int)x; if (x > 0.0f && (float)i != x) i++; return (float)i; }
static inline float floor(float x) { return psx_floorf(x); }
static inline double floor(double x) { return (double)psx_floorf((float)x); }
static inline float ceil(float x) { return psx_ceilf(x); }
static inline double ceil(double x) { return (double)psx_ceilf((float)x); }
static inline int floor(int x) { return x; }
static inline int ceil(int x) { return x; }
static inline float fabs(float x) { return x < 0.0f ? -x : x; }
static inline double fabs(double x) { return x < 0.0 ? -x : x; }
static inline float abs(float x) { return x < 0.0f ? -x : x; }
static inline double abs(double x) { return x < 0.0 ? -x : x; }
static inline double pow(double a, double b) {
    int n = (int)b;
    if ((double)n == b) {
        if (n < 0) { n = -n; a = 1.0 / a; }
        double r = 1.0;
        while (n > 0) { if (n & 1) r *= a; a *= a; n >>= 1; }
        return r;
    }
    return a; /* only integer exponents are used by the game */
}
static inline float sqrt(float x) {
    if (x <= 0.0f) return 0.0f;
    float g = x > 1.0f ? x * 0.5f : 1.0f;
    for (int i = 0; i < 16; i++) g = 0.5f * (g + x / g);
    return g;
}

namespace std {

template<class T> inline void swap(T& a, T& b) { T t = a; a = b; b = t; }
template<class T> inline const T& min(const T& a, const T& b) { return (b < a) ? b : a; }
template<class T> inline const T& max(const T& a, const T& b) { return (a < b) ? b : a; }

/* ------------------------------ vector ------------------------------ */
template<class T>
class vector {
    T* d_;
    unsigned n_, cap_;
    void grow_(unsigned need) {
        if (need <= cap_) return;
        unsigned nc = cap_ ? cap_ * 2 : 4;
        while (nc < need) nc *= 2;
        T* nd = new T[nc];
        for (unsigned i = 0; i < n_; i++) nd[i] = d_[i];
        delete[] d_;
        d_ = nd; cap_ = nc;
    }
public:
    vector() : d_(0), n_(0), cap_(0) {}
    explicit vector(unsigned n) : d_(0), n_(n), cap_(n) {
        if (n) { d_ = new T[n]; }
    }
    vector(const vector& o) : d_(0), n_(0), cap_(0) {
        if (o.n_) { d_ = new T[o.n_]; cap_ = o.n_; n_ = o.n_; for (unsigned i = 0; i < n_; i++) d_[i] = o.d_[i]; }
    }
    vector(vector&& o) : d_(o.d_), n_(o.n_), cap_(o.cap_) { o.d_ = 0; o.n_ = 0; o.cap_ = 0; }
    ~vector() { delete[] d_; }
    vector& operator=(const vector& o) {
        if (this == &o) return *this;
        delete[] d_; d_ = 0; n_ = 0; cap_ = 0;
        if (o.n_) { d_ = new T[o.n_]; cap_ = o.n_; n_ = o.n_; for (unsigned i = 0; i < n_; i++) d_[i] = o.d_[i]; }
        return *this;
    }
    vector& operator=(vector&& o) {
        if (this == &o) return *this;
        delete[] d_;
        d_ = o.d_; n_ = o.n_; cap_ = o.cap_;
        o.d_ = 0; o.n_ = 0; o.cap_ = 0;
        return *this;
    }
    void push_back(const T& v) { grow_(n_ + 1); d_[n_++] = v; }
    void push_back(T&& v) { grow_(n_ + 1); d_[n_++] = (T&&)v; }
    void pop_back() { if (n_) n_--; }
    void clear() { n_ = 0; }
    void reserve(unsigned n) { if (n > cap_) grow_(n); }
    void resize(unsigned n) {
        if (n > cap_) grow_(n);
        if (n > n_) { /* default-init new elements by assignment from T() */ for (unsigned i = n_; i < n; i++) d_[i] = T(); }
        n_ = n;
    }
    unsigned size() const { return n_; }
    bool empty() const { return n_ == 0; }
    T* data() { return d_; }
    const T* data() const { return d_; }
    T& operator[](unsigned i) { return d_[i]; }
    const T& operator[](unsigned i) const { return d_[i]; }
    T& at(unsigned i) { return d_[i]; }
    const T& at(unsigned i) const { return d_[i]; }
    T& back() { return d_[n_ - 1]; }
    const T& back() const { return d_[n_ - 1]; }
    T& front() { return d_[0]; }
    T* begin() { return d_; }
    T* end() { return d_ + n_; }
    const T* begin() const { return d_; }
    const T* end() const { return d_ + n_; }
    T* erase(T* it) {
        unsigned idx = (unsigned)(it - d_);
        for (unsigned i = idx; i + 1 < n_; i++) d_[i] = d_[i + 1];
        if (n_) n_--;
        return d_ + idx;
    }
};

/* ------------------------------ string ------------------------------ */
class string {
    char* d_;
    unsigned n_, cap_;
    char sso_[16];
    void set_empty_() { d_ = sso_; sso_[0] = 0; n_ = 0; cap_ = 15; }
    void init_(const char* s, unsigned len) {
        n_ = len;
        if (len < 16) {
            d_ = sso_; cap_ = 15;
            if (len) memcpy(sso_, s, len);
            sso_[len] = 0;
        } else {
            d_ = (char*)malloc(len + 1);
            cap_ = len;
            memcpy(d_, s, len);
            d_[len] = 0;
        }
    }
    void release_() { if (d_ != sso_) free(d_); d_ = sso_; sso_[0] = 0; n_ = 0; cap_ = 15; }
public:
    static const size_t npos = (size_t)-1;
    string() { set_empty_(); }
    string(const char* s) { set_empty_(); if (s) init_(s, (unsigned)strlen(s)); }
    string(const char* s, unsigned len) { set_empty_(); init_(s, len); }
    string(char c) { set_empty_(); char b[2] = { c, 0 }; init_(b, 1); }
    string(const string& o) { set_empty_(); if (o.n_) init_(o.d_, o.n_); }
    string(string&& o) {
        if (o.d_ == o.sso_) { set_empty_(); init_(o.d_, o.n_); }
        else { d_ = o.d_; n_ = o.n_; cap_ = o.cap_; o.set_empty_(); }
    }
    ~string() { if (d_ != sso_) free(d_); }
    string& operator=(const string& o) {
        if (this == &o) return *this;
        if (d_ != sso_) free(d_);
        set_empty_();
        if (o.n_) init_(o.d_, o.n_);
        return *this;
    }
    string& operator=(string&& o) {
        if (this == &o) return *this;
        if (d_ != sso_) free(d_);
        if (o.d_ == o.sso_) { set_empty_(); init_(o.d_, o.n_); }
        else { d_ = o.d_; n_ = o.n_; cap_ = o.cap_; o.set_empty_(); }
        return *this;
    }
    string& operator=(const char* s) {
        if (d_ != sso_) free(d_);
        set_empty_();
        if (s) init_(s, (unsigned)strlen(s));
        return *this;
    }
    const char* c_str() const { return d_; }
    const char* data() const { return d_; }
    unsigned size() const { return n_; }
    unsigned length() const { return n_; }
    bool empty() const { return n_ == 0; }
    void clear() { n_ = 0; d_[0] = 0; }
    void reserve(unsigned n) {
        if (n <= cap_) return;
        char* nd = (char*)malloc(n + 1);
        if (n_) memcpy(nd, d_, n_);
        nd[n_] = 0;
        if (d_ != sso_) free(d_);
        d_ = nd; cap_ = n;
    }
    char& operator[](unsigned i) { return d_[i]; }
    char operator[](unsigned i) const { return d_[i]; }
    char& at(unsigned i) { return d_[i]; }
    char at(unsigned i) const { return d_[i]; }
    void push_back(char c) {
        if (n_ + 1 > cap_) reserve(cap_ < 15 ? 15 : cap_ * 2);
        d_[n_++] = c; d_[n_] = 0;
    }
    void append(const char* s) {
        unsigned l = (unsigned)strlen(s);
        if (n_ + l > cap_) { unsigned nc = cap_ * 2; if (nc < n_ + l) nc = n_ + l; reserve(nc); }
        memcpy(d_ + n_, s, l); n_ += l; d_[n_] = 0;
    }
    void append(const string& o) { if (o.n_) append(o.c_str()); }
    string& operator+=(char c) { push_back(c); return *this; }
    string& operator+=(const char* s) { append(s); return *this; }
    string& operator+=(const string& o) { append(o); return *this; }
    string substr(unsigned pos, unsigned len = (unsigned)-1) const {
        if (pos >= n_) return string();
        if (len == (unsigned)-1 || pos + len > n_) len = n_ - pos;
        return string(d_ + pos, len);
    }
    unsigned find(const char* sub, unsigned pos = 0) const {
        if (!sub || !*sub) return pos <= n_ ? pos : (unsigned)npos;
        unsigned sl = (unsigned)strlen(sub);
        if (sl > n_) return (unsigned)npos;
        for (unsigned i = pos; i + sl <= n_; i++) {
            if (d_[i] == sub[0]) {
                unsigned j = 1; while (j < sl && d_[i + j] == sub[j]) j++;
                if (j == sl) return i;
            }
        }
        return (unsigned)npos;
    }
    unsigned find(const string& sub, unsigned pos = 0) const { return find(sub.c_str(), pos); }
    unsigned find(char c, unsigned pos = 0) const {
        for (unsigned i = pos; i < n_; i++) if (d_[i] == c) return i;
        return (unsigned)npos;
    }
    bool operator==(const char* s) const { return strcmp(c_str(), s ? s : "") == 0; }
    bool operator!=(const char* s) const { return !(*this == s); }
    bool operator==(const string& o) const { return n_ == o.n_ && (n_ == 0 || memcmp(c_str(), o.c_str(), n_) == 0); }
    bool operator!=(const string& o) const { return !(*this == o); }
    bool operator<(const string& o) const { return strcmp(c_str(), o.c_str()) < 0; }
};

inline string operator+(const string& a, const string& b) { string r(a); r += b; return r; }
inline string operator+(const char* a, const string& b) { string r(a); r += b; return r; }
inline string operator+(const string& a, const char* b) { string r(a); r += b; return r; }
inline string operator+(const string& a, char b) { string r(a); r += b; return r; }
inline bool operator==(const char* a, const string& b) { return b == a; }
inline bool operator!=(const char* a, const string& b) { return b != a; }

typedef string wstring;

inline string to_string(int v) {
    char b[16]; int n = 0; unsigned u;
    if (v < 0) { u = (unsigned)(-(long)v); } else u = (unsigned)v;
    do { b[n++] = (char)('0' + (u % 10)); u /= 10; } while (u);
    if (v < 0) b[n++] = '-';
    char out[16];
    for (int i = 0; i < n; i++) out[i] = b[n - 1 - i];
    return string(out, (unsigned)n);
}
inline string to_string(unsigned int v) {
    char b[16]; int n = 0;
    do { b[n++] = (char)('0' + (v % 10)); v /= 10; } while (v);
    char out[16];
    for (int i = 0; i < n; i++) out[i] = b[n - 1 - i];
    return string(out, (unsigned)n);
}
inline string to_string(long v) { return to_string((int)v); }
inline string to_string(unsigned long v) { return to_string((unsigned int)v); }

/* ------------------------------ pair / map ------------------------------ */
template<class A, class B>
struct pair {
    A first; B second;
    pair() : first(), second() {}
    pair(const A& a, const B& b) : first(a), second(b) {}
};
template<class A, class B> inline pair<A, B> make_pair(const A& a, const B& b) { return pair<A, B>(a, b); }

template<class K, class V>
class unordered_map {
public:
    struct Entry { K first; V second; };
private:
    vector<Entry> e_;
    vector<int> buckets_;   // index + 1 into e_, 0 = empty
    unsigned used_;
    static unsigned hash_(const K& k) { return ((unsigned)(unsigned long)k) * 2654435761u; }
    void rehash_(unsigned nb) {
        buckets_.clear();
        buckets_.resize(nb);
        for (unsigned i = 0; i < nb; i++) buckets_[i] = 0;
        used_ = 0;
        for (unsigned i = 0; i < e_.size(); i++) {
            unsigned m = nb - 1;
            unsigned h = hash_(e_[i].first) & m;
            while (buckets_[h]) h = (h + 1) & m;
            buckets_[h] = (int)i + 1;
            used_++;
        }
    }
    int find_slot_(const K& k) const {
        unsigned m = (unsigned)buckets_.size() - 1;
        unsigned h = hash_(k) & m;
        while (buckets_[h]) {
            int idx = buckets_[h] - 1;
            if (e_[idx].first == k) return idx;
            h = (h + 1) & m;
        }
        return -1;
    }
    void insert_index_(int idx) {
        unsigned m = (unsigned)buckets_.size() - 1;
        unsigned h = hash_(e_[idx].first) & m;
        while (buckets_[h]) h = (h + 1) & m;
        buckets_[h] = idx + 1;
        used_++;
        if (used_ * 10 >= buckets_.size() * 7) rehash_(buckets_.size() * 2);
    }
public:
    unordered_map() : used_(0) {}
    V& operator[](const K& k) {
        if (buckets_.empty()) rehash_(16);
        int idx = find_slot_(k);
        if (idx >= 0) return e_[idx].second;
        Entry en; en.first = k; en.second = V();
        e_.push_back(en);
        insert_index_((int)e_.size() - 1);
        return e_.back().second;
    }
    V& at(const K& k) { return (*this)[k]; }
    void insert(const pair<K, V>& p) {
        if (buckets_.empty()) rehash_(16);
        int idx = find_slot_(p.first);
        if (idx >= 0) { e_[idx].second = p.second; return; }
        Entry en; en.first = p.first; en.second = p.second;
        e_.push_back(en);
        insert_index_((int)e_.size() - 1);
    }
    unsigned size() const { return e_.size(); }
    bool empty() const { return e_.size() == 0; }
    void clear() {
        e_.clear();
        for (unsigned i = 0; i < buckets_.size(); i++) buckets_[i] = 0;
        used_ = 0;
    }
    Entry* begin() { return e_.begin(); }
    Entry* end() { return e_.end(); }
    const Entry* begin() const { return e_.begin(); }
    const Entry* end() const { return e_.end(); }
};
template<class K, class V> using map = unordered_map<K, V>;

/* ------------------------------ sort ------------------------------ */
template<class T, class Cmp>
inline void sort(T* first, T* last, Cmp cmp) {
    for (T* i = first + 1; i < last; i++) {
        T v = *i;
        T* j = i;
        while (j > first && cmp(v, *(j - 1))) { *j = *(j - 1); j--; }
        *j = v;
    }
}

/* ------------------------------ ifstream ------------------------------ */
/* Implemented in psx_compat.cpp using the CD asset archive */
class ifstream {
    char* buf_;
    unsigned size_, pos_;
    bool ok_;
    bool opened_;
public:
    ifstream();
    ~ifstream();
    void open(const char* path);
    void open(const string& path) { open(path.c_str()); }
    void close();
    bool is_open() const { return opened_; }
    bool getline(char* out, int maxn);
    ifstream& operator>>(int& v);
    ifstream& operator>>(float& v);
    operator bool() const { return ok_; }
    bool operator!() const { return !ok_; }
};

} // namespace std
