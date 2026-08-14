#ifndef GLOBAL_H_
#define GLOBAL_H_

#include <string>
#include <algorithm>

static inline void ltrim( std::string& s)
{
	s.erase( s.begin(), std::find_if( s.begin(), s.end(), std::not1( std::ptr_fun<int, int>( isspace))));
}

static inline void rtrim( std::string& s)
{
	s.erase( std::find_if( s.rbegin(), s.rend(), std::not1(std::ptr_fun<int, int>(isspace))).base(), s.end());
}

static inline void trim( std::string& s)
{
	ltrim( s);
	rtrim( s);
}


std::string do_readlink(std::string const& path);


#endif
