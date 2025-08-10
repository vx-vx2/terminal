#include "cr3.h"

namespace cr3
{
	void crypt(int64_t& n, int key)
	{
		n = n ^ 12 ^ 3 ^ (key >> 5) & 0xFFFFFFFFF ^ 32 ^ ((key ^ 32 >> 12 & key) & (key ^ 64 >> 44 & key)) ^ (key * 0x9E3779B9) ^ (key ^ 0xA5A5A5A5);
	}
}