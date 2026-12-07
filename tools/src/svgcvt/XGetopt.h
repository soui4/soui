// XGetopt.h  Version 1.2
//
// Author:  Hans Dietrich
//          hdietrich2@hotmail.com
//
// This software is released into the public domain.
// You are free to use it in any way you like.
//
// This software is provided "as is" with no expressed
// or implied warranty.  I accept no liability for any
// damage or loss of business that this software may cause.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef XGETOPT_H
#define XGETOPT_H

// 不用 optarg/optind：POSIX <unistd.h> 已把 optarg 声明为 char*，而本工具的
// TCHAR 在 UNICODE 构建下是 wchar_t，同名会直接冲突。加 x 前缀隔离。
extern int xoptind, xopterr;
extern TCHAR *xoptarg;

int xgetopt(int argc, TCHAR *argv[], const TCHAR *optstring);

#endif //XGETOPT_H
