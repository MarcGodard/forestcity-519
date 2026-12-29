# For tools/vr_test.sh: Monado with its make-believe headset, a screen in memory and Mesa's software OpenGL and Vulkan. No graphics card needed.
FROM fedora:43
RUN dnf -y -q install --setopt=install_weak_deps=False monado openxr-libs xorg-x11-server-Xvfb mesa-dri-drivers mesa-vulkan-drivers mesa-libGL mesa-libEGL cairo freetype fontconfig alsa-lib libX11 libXi libXfixes libXrandr zlib ImageMagick procps-ng xdotool dejavu-sans-fonts liberation-fonts vulkan-tools glx-utils python3
