cd thirdparty

copy /Y tiff-4.2.0\libtiff\tif_config.vc.h tiff-4.2.0\libtiff\tif_config.h
copy /Y tiff-4.2.0\libtiff\tiffconf.vc.h tiff-4.2.0\libtiff\tiffconf.h
copy /Y libpng-1.6.21\scripts\pnglibconf.h.prebuilt libpng-1.6.21\pnglibconf.h

cd ../toonz

IF NOT EXIST build mkdir build
cd build

REM Setup for local builds
set MSVCVERSION="Visual Studio 17 2022"
set BOOST_ROOT=C:\boost\boost_1_87_0
set OPENCV_DIR=C:\opencv\4110\build
set QT_PATH=C:\Qt\6.10.2\msvc2022_64

REM These are effective when running from Actions
IF EXIST C:\local\boost_1_87_0 set BOOST_ROOT=C:\local\boost_1_87_0
IF EXIST C:\tools\opencv set OPENCV_DIR=C:\tools\opencv\build

IF EXIST ..\..\thirdparty\qt\6.10.2\msvc2022_64 set QT_PATH=..\..\thirdparty\qt\6.10.2\msvc2022_64

set WITH_WINTAB=Y
set WITH_CANON=N
IF EXIST ..\..\thirdparty\canon\Header set WITH_CANON=Y

set WITH_GPHOTO2=N
IF EXIST ..\..\thirdparty\libgphoto2\include set WITH_GPHOTO2=Y

cmake ..\sources -G %MSVCVERSION%  -Ax64 -DQT_PATH=%QT_PATH% -DBOOST_ROOT=%BOOST_ROOT% -DOpenCV_DIR=%OPENCV_DIR% -DWITH_CANON=%WITH_CANON% -DWITH_GPHOTO2=%WITH_GPHOTO2% -DWITH_WINTAB=%WITH_WINTAB% || exit /b 1


IF EXIST C:\ProgramData\chocolatey\bin\cl.exe (
 	msbuild /p:CLToolPath=C:\ProgramData\chocolatey\bin /p:UseMultiToolTask=true /p:Configuration=RelWithDebInfo /m /verbosity:minimal ALL_BUILD.vcxproj || exit /b 1
) ELSE (
	msbuild /p:Configuration=RelWithDebInfo /m /verbosity:minimal ALL_BUILD.vcxproj || exit /b 1
)

REM Fail the build if Ztoryc.exe wasn't actually produced (msbuild may report
REM partial-success exits even when the final exe link failed).  Without this
REM check the packaging step silently ships a portable .zip missing Ztoryc.exe.
IF NOT EXIST RelWithDebInfo\Ztoryc.exe (
    echo ERROR: RelWithDebInfo\Ztoryc.exe was not produced by msbuild.
    exit /b 1
)

cd ../..
