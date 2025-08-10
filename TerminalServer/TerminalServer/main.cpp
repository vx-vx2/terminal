#include "pch.h"



int main()
{
	if (!terminal::server_run())
		std::cout << "Startup failed" << std::endl;
	return 0;
}
