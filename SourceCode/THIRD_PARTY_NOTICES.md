# Third-Party Notices / 第三方组件声明

本项目中包含或链接了以下第三方开源组件。各组件的原始版权与许可证声明保持不变。

## 1. Dear ImGui

- Version: 1.88
- Author: Omar Cornut and contributors (`ocornut/imgui`)
- Location: `Sekiro Weapon Wheel/Graphics/imgui/`
- License: MIT License (原始许可证文件已包含在 `Sekiro Weapon Wheel/Graphics/imgui/LICENSE.txt`)

MIT License

Copyright (c) 2014-2022 Omar Cornut

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## 2. MinHook

- Author: Tsuda Kageyu
- Copyright: Copyright (C) 2009-2017 Tsuda Kageyu. All rights reserved.
- Location: `Sekiro Weapon Wheel/Graphics/kiero/minhook/`
- License: BSD 2-Clause License (完整文本同时保留在 `MinHook.h` 文件头中)

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## 3. kiero

- Version: 1.2.6 (`KIERO_VERSION`)
- Location: `Sekiro Weapon Wheel/Graphics/kiero/`
- Note: 用于 D3D11 Present 挂钩的轻量级 Hook 封装库，随原项目源码一并包含，原始源码与文件结构保持不变。

## 4. Google Noto Sans 字体（仅用于运行资源，未包含在本源码仓库中）

- 原 MOD 的 `WeaponWheelResources` 中包含 `NotoSans.ttf` 及 `NotoSansTC/SC/KR/Thai-Bold.otf` 等字体。
- Noto Sans 系列字体由 Google 发布，通常基于 **SIL Open Font License 1.1 (OFL-1.1)** 授权。
- 如果你获得了原版作者许可并要将字体文件打包进发布包，请一并放入该字体官方包附带的 `OFL.txt` 许可证全文；如无许可，请不要把字体文件上传到代码仓库。
