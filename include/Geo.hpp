#ifndef __GEOMETRY_HPP__
#define __GEOMETRY_HPP__
#include <vector>

struct FACE {
	int v1;
	int v2;
	int v3;
	FACE(int v1, int v2, int v3) :
		v1(v1), v2(v2), v3(v3) {}
};

#endif // __GEOMETRY_HPP__