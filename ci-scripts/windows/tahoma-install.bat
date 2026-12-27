if not exist C:\tools\opencv\build (
  choco install opencv --version=4.11.0 -y
) else (
  echo OpenCV already present ^(CI cache^), skipping choco opencv.
)
if not exist C:\local\boost_1_87_0 (
  choco install boost-msvc-14.3 --version=1.87.0 -y
) else (
  echo Boost already present ^(CI cache^), skipping choco boost.
)

if not exist thirdparty\qt\6.10.2\msvc2022_64\bin\windeployqt.exe (
  python -m pip install aqtinstall==3.3.0 || exit /b 1
  python -m aqt install-qt windows desktop 6.10.2 win64_msvc2022_64 -m qt5compat qtmultimedia qtserialport -O thirdparty\qt || exit /b 1
) else (
  echo Qt 6 already present, skipping download.
)
