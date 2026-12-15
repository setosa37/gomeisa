# 개발 환경

Gomeisa 커널의 빌드·실행이 공식적으로 검증되는 환경을 서술합니다.  
빌드·실행 환경은 도커 이미지 배포를 고려하고 있습니다. (TBD)  

## setosa37 환경
이 환경은 setosa37이 빌드·실행을 검증하는 기준 환경입니다.  
버전은 모두 Arch Linux 롤링 릴리즈 기준 최신이며, 오차범위는 최대 3일로 목표됩니다.  

|항목|종류|
|:--:|:--:|
|호스트 OS|Arch Linux|
|RISC-V gcc|`riscv64-elf-gcc`|
|i386 gcc|`i386-elf-gcc`|
|RISC-V QEMU|`qemu-system-riscv32`|
|i386 QEMU|`qemu-system-i386`|
|파이썬|`python` (Python 3)|

### 설치
`yay`가 설치되어있음을 전제합니다.
```bash
yay -S riscv64-elf-gcc i386-elf-gcc \
qemu-base qemu-system-riscv32 qemu-system-i386 \
python
```
`i386-elf-gcc`는 AUR 패키지로, 빌드가 진행됩니다.

> 2026년 12월 14일 기준 i386-elf-gcc의 경우 빌드 과정에서 check() 실패로 패키징 실패하는 경우를 발견했습니다.  
> 호스트 아키텍처를 대상으로 i386 테스트를 진행하다가 실패하는 이슈이니 같은 문제가 발생하면 스킵해도 문제 없습니다.  
> `yay -S --mflags "--nocheck" i386-elf-gcc`  
