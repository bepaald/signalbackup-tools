#include "signalbackup.ih"

#include "../common_filesystem.h"

bool SignalBackup::isBackupV2(std::string const &dir) const
{
  /*
    V2 backup:

    inputdir
    |- files/
    |  |- XX/ [probably many directories with 2 char hex names]
    |- signal-backup-YYYY-MM-DD-hh:mm:ss/ [possibly multiple]
    |  |- files
    |  |- main
    |  |- metadata

   */

  auto isBackupV2Part = [](std::string const &d) STATICLAMBDA
  {
    return bepaald::fileOrDirExists(d + "/files") && !bepaald::isDir(d + "/files") &&
      bepaald::fileOrDirExists(d + "/main") && !bepaald::isDir(d + "/main") &&
      bepaald::fileOrDirExists(d + "/metadata") && !bepaald::isDir(d + "/metadata");
  };

  if (bepaald::isDir(dir + "/files"))
  {
    // find any directory named 'signal-backup-*'
    std::error_code ec;
    std::filesystem::directory_iterator dirit(dir, ec);
    for (auto const &p : dirit)
      if (STRING_STARTS_WITH(p.path().filename().string(), "signal-backup-") &&
          bepaald::isDir(p.path().string()) &&
          isBackupV2Part(p.path().string()))
        return true;
  }
  else
    return isBackupV2Part(dir); // wrong directory was passed, but stil...

  return false;
}
