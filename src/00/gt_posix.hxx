#ifndef _GT_POSIX_HXX_
#define _GT_POSIX_HXX_

/*
  Replacements for the parts of windows.h and tchar.h that GT2 uses, for POSIX systems (e.g. macOS).
  POSIX builds are always narrow: TCHAR is char and strings are UTF-8.
  Included by gt_stdafx.hxx only if _WIN32 is not defined.
 */

#include <alloca.h>
#include <cctype>
#include <cstdarg>
#include <cstddef>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#include <strings.h>
#include <unistd.h>

#ifdef _UNICODE
#error POSIX builds do not support _UNICODE
#endif

// Win32 integer types (LLP64 sizes)
typedef int                BOOL;
typedef int                INT;
typedef unsigned char      BYTE;
typedef unsigned short     WORD;
typedef uint32_t           DWORD;
typedef int32_t            LONG;
typedef uint32_t           ULONG;
typedef unsigned int       UINT;
typedef uintptr_t          ULONG_PTR;
typedef uintptr_t          DWORD_PTR;
typedef int64_t            __int64;
typedef void*              LPVOID;
typedef const void*        LPCVOID;
typedef void*              HANDLE;
typedef void*              HINSTANCE;
typedef void*              HMODULE;

typedef DWORD              LCID;

#define INVALID_HANDLE_VALUE ((HANDLE) (intptr_t) -1)

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef MAX_PATH
#define MAX_PATH 1024
#endif
#define _MAX_PATH          MAX_PATH

#define LOBYTE(w)          ((BYTE) (((DWORD_PTR) (w)) & 0xff))
#define HIBYTE(w)          ((BYTE) ((((DWORD_PTR) (w)) >> 8) & 0xff))

#define _alloca            alloca

// TCHAR
typedef char               TCHAR;
typedef char*              LPTSTR;
typedef const char*        LPCTSTR;
typedef char*              LPSTR;
typedef const char*        LPCSTR;

// Wide strings in GT2 are UTF-16 read from files, so they are char16_t on POSIX (wchar_t has 32 bits there)
typedef char16_t           WCHAR;
typedef WCHAR*             LPWSTR;
typedef const WCHAR*       LPCWSTR;
typedef std::u16string     gtwstring;
#define GT_WSTR(x)         u ## x

inline size_t wcslen (const WCHAR* s)
{
  const WCHAR* p = s;
  while (*p)
    ++p;
  return size_t (p - s);
}

inline int wcscmp (const WCHAR* s1, const WCHAR* s2)
{
  while (*s1 && *s1 == *s2)
  {
    ++s1;
    ++s2;
  }
  return int (*s1) - int (*s2);
}

#define _T(x)              x
#define _TEXT(x)           x
#define TEXT(x)            x

#define _tcslen            strlen
#define _tcscmp            strcmp
#define _tcsncmp           strncmp
#define _tcsicmp           strcasecmp
#define _tcsnicmp          strncasecmp
#define _tcscpy            strcpy
#define _tcsncpy           strncpy
#define _tcscat            strcat
#define _tcschr            strchr
#define _tcsrchr           strrchr
#define _tcsstr            strstr
#define _tcspbrk           strpbrk
#define _tcstol            strtol
#define _ttol              atol
#define _ttoi              atoi
#define _stprintf          _gt_stprintf
#define _vstprintf         _gt_vstprintf
#define _sntprintf         _gt_sntprintf
#define _vsntprintf        _gt_vsntprintf
#define _ftprintf          _gt_ftprintf
#define _tprintf           _gt_tprintf
#define _tfopen            fopen
#define _istspace          isspace
#define _istalnum          isalnum
#define _istdigit          isdigit
#define _istalpha          isalpha
#define _totupper          toupper
#define _totlower          tolower

#define _stricmp           strcasecmp
#define _strnicmp          strncasecmp
#define stricmp            strcasecmp
#define strnicmp           strncasecmp

inline int _memicmp (const void* p1, const void* p2, size_t n)
{
  const unsigned char* a = (const unsigned char*) p1;
  const unsigned char* b = (const unsigned char*) p2;
  for (size_t i = 0; i < n; ++i)
  {
    const int d = tolower (a[i]) - tolower (b[i]);
    if (d != 0)
      return d;
  }
  return 0;
}

inline char* CharLowerA (char* s)
{
  for (char* p = s; *p; ++p)
    *p = char (tolower ((unsigned char) *p));
  return s;
}

/*
  The format strings use the MSVC length modifiers: "%I64d" for 64 bit values and "%ld"/"%lu"/"%lx" for
  32 bit values (long has 32 bits on Windows). Convert them to "%lld" and "%d"/"%u"/"%x".
  pBuf must have at least the size of pFmt (the result is never longer).
 */
inline const char* _gt_posix_fmt (const char* pFmt, char* pBuf)
{
  char* d = pBuf;
  const char* s = pFmt;
  while (*s)
  {
    if (*s != '%')
    {
      *d++ = *s++;
      continue;
    }
    *d++ = *s++;
    if (*s == '%')
    {
      *d++ = *s++;
      continue;
    }

    // flags, width and precision
    while (*s && strchr ("-+ #0123456789.*", *s))
      *d++ = *s++;

    if (s[0] == 'I' && s[1] == '6' && s[2] == '4')
    {
      *d++ = 'l';
      *d++ = 'l';
      s += 3;
      // "%I64ld" is "%I64d"
      if (s[0] == 'l' && s[1] && strchr ("diouxX", s[1]))
        ++s;
    }
    else
    if (s[0] == 'l' && s[1] && strchr ("diouxX", s[1]))
    {
      // 32 bit
      ++s;
    }
  }
  *d = 0;
  return pBuf;
}

#define GT_POSIX_FMT(f)    _gt_posix_fmt ((f), (char*) alloca (strlen (f) + 1))

inline int _gt_vstprintf (char* pBuf, const char* pFmt, va_list args)
{
  return vsprintf (pBuf, GT_POSIX_FMT (pFmt), args);
}

inline int _gt_vsntprintf (char* pBuf, size_t nBufLen, const char* pFmt, va_list args)
{
  return vsnprintf (pBuf, nBufLen, GT_POSIX_FMT (pFmt), args);
}

inline int _gt_stprintf (char* pBuf, const char* pFmt, ...)
{
  va_list args;
  va_start (args, pFmt);
  const int ret = vsprintf (pBuf, GT_POSIX_FMT (pFmt), args);
  va_end (args);
  return ret;
}

inline int _gt_sntprintf (char* pBuf, size_t nBufLen, const char* pFmt, ...)
{
  va_list args;
  va_start (args, pFmt);
  const int ret = vsnprintf (pBuf, nBufLen, GT_POSIX_FMT (pFmt), args);
  va_end (args);
  return ret;
}

inline int _gt_ftprintf (FILE* f, const char* pFmt, ...)
{
  va_list args;
  va_start (args, pFmt);
  const int ret = vfprintf (f, GT_POSIX_FMT (pFmt), args);
  va_end (args);
  return ret;
}

inline int _gt_tprintf (const char* pFmt, ...)
{
  va_list args;
  va_start (args, pFmt);
  const int ret = vprintf (GT_POSIX_FMT (pFmt), args);
  va_end (args);
  return ret;
}

// MBCS navigation is plain pointer arithmetic for single byte strings
inline char*       _tcsinc  (const char* s)                  { return const_cast <char*> (s + 1); }
inline char*       _tcsninc (const char* s, size_t n)        { return const_cast <char*> (s + n); }
inline char*       _tcsdec  (const char* start, const char* s) { return s > start ? const_cast <char*> (s - 1) : NULL; }
inline char*       _tcsset  (char* s, int c)                 { for (char* p = s; *p; ++p) *p = char (c); return s; }

#define ERROR_SUCCESS              0

// file attributes: there are no compressed or offline files
#define FILE_ATTRIBUTE_DIRECTORY   0x00000010
#define FILE_ATTRIBUTE_COMPRESSED  0x00000800
#define FILE_ATTRIBUTE_OFFLINE     0x00001000

inline DWORD GetFileAttributes (LPCTSTR sFilename)
{
  return access (sFilename, F_OK) == 0 ? 0 : DWORD (-1);
}

// the output is UTF-8
inline UINT GetACP ()
{
  return 65001;
}

inline BOOL IsBadStringPtr (LPCTSTR /* p */, size_t /* nMax */)
{
  return FALSE;
}

// PE resource types from WinUser.h
#define RT_CURSOR        1
#define RT_BITMAP        2
#define RT_ICON          3
#define RT_MENU          4
#define RT_DIALOG        5
#define RT_STRING        6
#define RT_FONTDIR       7
#define RT_FONT          8
#define RT_ACCELERATOR   9
#define RT_RCDATA        10
#define RT_MESSAGETABLE  11
#define RT_GROUP_CURSOR  12
#define RT_GROUP_ICON    14
#define RT_VERSION       16
#define RT_DLGINCLUDE    17
#define RT_PLUGPLAY      19
#define RT_VXD           20
#define RT_ANICURSOR     21
#define RT_ANIICON       22
#define RT_HTML          23
#define RT_MANIFEST      24

// debugging and fatal errors
inline void DebugBreak ()
{
  raise (SIGTRAP);
}

inline void FatalAppExit (UINT /* nAction */, LPCTSTR sMessageText)
{
  fprintf (stderr, "%s\n", sMessageText);
  exit (1);
}

#endif
