#include "gt_filesearch.hxx"

#ifndef _WIN32
#include <dirent.h>
#include <fnmatch.h>
#include <sys/stat.h>
#endif

namespace GT {

#ifndef _WIN32

/*! POSIX implementation with opendir/readdir. The search mask is "path/pattern",
    where pattern may contain the wildcards '*' and '?' (matched case insensitive like on Windows).
 */
//--------------------------------------------------------------------
struct FileSearchData
//--------------------------------------------------------------------
{
  DIR*    pDir;
  pstring sPath;       //!< directory including the trailing '/'
  pstring sPattern;
  pstring sName;       //!< name of the current entry
  file_t  nSize;
  bool    bIsDir;

  FileSearchData ()
    : pDir   (NULL),
      nSize  (0),
      bIsDir (false)
  {}

  //! read the next matching entry; returns false if there is none
  bool ReadNext ()
  {
    if (pDir == NULL)
      return false;

    struct dirent* pEntry;
    while ((pEntry = ::readdir (pDir)) != NULL)
    {
      if (::fnmatch (sPattern.c_str (), pEntry->d_name, FNM_CASEFOLD) != 0)
        continue;

      const pstring sFull = sPath + pEntry->d_name;
      struct stat aStat;
      // follow symbolic links; skip dangling ones
      if (::stat (sFull.c_str (), &aStat) != 0)
        continue;

      sName  = pEntry->d_name;
      nSize  = file_t (aStat.st_size);
      bIsDir = S_ISDIR (aStat.st_mode);
      return true;
    }
    return false;
  }
};

#else

//--------------------------------------------------------------------
struct FileSearchData
//--------------------------------------------------------------------
{
  HANDLE          nHandle;
  WIN32_FIND_DATA sr;

  FileSearchData ()
    : nHandle (0L)
  {}
};

#endif

//--------------------------------------------------------------------
FileSearch::FileSearch ()
//--------------------------------------------------------------------
  : m_bError  (false),
    m_bOpened (false),
    m_pData   (new FileSearchData)
{}

//--------------------------------------------------------------------
FileSearch::~FileSearch ()
//--------------------------------------------------------------------
{
  FindClose ();
  delete m_pData;
}

//--------------------------------------------------------------------
void GT_CALL FileSearch::FindFirst (LPCTSTR sFilename)
//--------------------------------------------------------------------
{
  ASSERT (sFilename);

  FindClose ();

  if (!m_bError)
  {
    m_bOpened = true;
#ifndef _WIN32
    const pstring sMask (sFilename);
    const pstring::size_type nSep = sMask.find_last_of (_T ('/'));
    if (nSep == pstring::npos)
    {
      m_pData->sPath.clear ();
      m_pData->sPattern = sMask;
    }
    else
    {
      m_pData->sPath.assign (sMask, 0, nSep + 1);
      m_pData->sPattern.assign (sMask, nSep + 1, pstring::npos);
    }
    m_pData->pDir = ::opendir (m_pData->sPath.empty () ? "." : m_pData->sPath.c_str ());
    m_bError = !m_pData->ReadNext ();
#else
    m_pData->nHandle = ::FindFirstFile (sFilename, &m_pData->sr);
    m_bError = (m_pData->nHandle == INVALID_HANDLE_VALUE);
#endif
  }
}

//--------------------------------------------------------------------
void GT_CALL FileSearch::FindNext ()
//--------------------------------------------------------------------
{
  if (!m_bError)
  {
#ifndef _WIN32
    m_bError = !m_pData->ReadNext ();
#else
    m_bError = !::FindNextFile (m_pData->nHandle, &m_pData->sr);
#endif
  }
}

//--------------------------------------------------------------------
void GT_CALL FileSearch::FindClose ()
//--------------------------------------------------------------------
{
  if (!m_bOpened)
    return;

#ifndef _WIN32
  if (m_pData->pDir != NULL)
  {
    ::closedir (m_pData->pDir);
    m_pData->pDir = NULL;
  }
#else
  if (m_pData->nHandle != INVALID_HANDLE_VALUE)
    ::FindClose (m_pData->nHandle);
#endif

  m_bOpened = false;
  m_bError  = false;
}

//--------------------------------------------------------------------
LPCTSTR GT_CALL FileSearch::GetFilename () const
//--------------------------------------------------------------------
{
  static TCHAR sFilename[1024];

  if (m_bOpened)
  {
#ifndef _WIN32
    _tcsncpy (sFilename, m_pData->sName.c_str (), GT_ARRAY_SIZE (sFilename) - 1);
    sFilename[GT_ARRAY_SIZE (sFilename) - 1] = 0;
#else
    _tcscpy (sFilename, m_pData->sr.cFileName);
#endif
  }
  else
  {
    _tcscpy (sFilename, _T (""));
  }

  return sFilename;
}

//--------------------------------------------------------------------
file_t GT_CALL FileSearch::GetFilesize () const
//--------------------------------------------------------------------
{
#ifndef _WIN32
  return m_bOpened ? m_pData->nSize : FILESEARCH_ERROR;
#else
  return m_bOpened
           ? (file_t (m_pData->sr.nFileSizeHigh) << 32) + m_pData->sr.nFileSizeLow
           : FILESEARCH_ERROR;
#endif
}

//--------------------------------------------------------------------
gtuint32 GT_CALL FileSearch::GetAttr () const
//--------------------------------------------------------------------
{
#ifndef _WIN32
  return (m_bOpened ? gtuint32 (m_pData->bIsDir ? FA_SUBDIR : FA_NORMAL) : gtuint32 (FILESEARCH_ERROR));
#else
  return (m_bOpened ? m_pData->sr.dwFileAttributes : gtuint32 (FILESEARCH_ERROR));
#endif
}

//--------------------------------------------------------------------
bool GT_CALL FileSearch::IsDirectory () const
//--------------------------------------------------------------------
{
#ifndef _WIN32
  return (m_bOpened && m_pData->bIsDir);
#else
  return (m_bOpened && (m_pData->sr.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY));
#endif
}

}  // namespace GT
