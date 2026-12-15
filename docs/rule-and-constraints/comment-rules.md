# 주석 작성 규칙

TODO, STUB은 정말로 TODO, STUB일 때만 사용해야 합니다.

## 가독성 지침
함수와 매크로의 호출자 위치, 정의 위치 등을 주석으로 표기하는 것이 권장됩니다.  
헤더파일의 경로를 표기할 때는 편의상 include/를 생략합니다.  

### 심볼의 출처
헤더파일이나 링커에서 온 심볼 중 코드에서 사용하는 것 들을 다음 예시와 같이 정리하는 것이 권장됩니다.
```C
/* from arch/riscv32/linker.lds:
 * __bss_start
 * __bss_end
 * __stack_top
 */

/* from generated/kconfig.h:
 * CONFIG_RV_M_MODE
 */
```
어느 출처에서 어떤 심볼이 왔는지 `#include`문 블록 바로 하단에 모아서 표기합니다.  
다음 규칙을 따르세요.  
 - stdint.h의 uint32_t 등 C에서 기본 제공되는 것은 적지 않습니다.
 - 대문자 매크로는 그대로 적고, 소문자 매크로는 앞에 'macro '를 붙입니다. (예: macro list_add())

`extern`을 사용할 경우 다음 예시와 같이 `extern`문 바로 뒤에 표기합니다.  
```C
extern void kmain(void); /* defined in kernel/main.c */
extern void trap_entry(void); /* defined in arch/riscv32/trap.S */
```

심볼이 여러곳에서 정의될 경우에는 기본 경로를 적습니다.  
예를 들어, CONFIG_* 매크로들은 실제로는 generated/kconfig.h에서 정의되지 않았을 수 있지만 generated/kconfig.h에서 정의된 것으로 간주합니다.  

### 심볼의 정의 장소
헤더파일에서 심볼을 선언할 때는 해당 심볼이 실제로 정의되는 장소를 표기하는 것이 권장됩니다.
```C
int kstrcmp(const char *, const char *); /* defined in lib/string.c */
```

### 호출자 표기
여러 파일에서 사용하는 것이 아닌, 호출자가 분명히 정해져있는 함수는 호출자를 표기하는 것이 권장됩니다. 예시는 다음과 같습니다.  
```C
/* Called by arch/riscv32/boot.S with hartid, dtb_pa */
void setup(uint32_t hartid, paddr_t dtb_pa)
```

### 기대 상태 / 목표 상태
여러 파일에서 사용하는 것이 아닌, 호출 흐름이 분명히 정해져 있는 함수에 대해서 사용됩니다.  
주석 위치에서 기대되는 맥락 상태와 해당 함수 또는 블록이 끝난 시점에 목표되는 상태를 표기할 수 있습니다.  
```C
/* assumed context:
 * a0 - hartid is first parameter hartid
 * a1 - DTB address is second parameter dtb_pa
 * Core is S-Mode
 */

...

/* End State:
 * S-Mode Trap Handler is set
 * boot_cpu_id and firmware_info_pa is set
 * sie, sip are 0
 */

/* Called by arch/riscv32/boot.S with hartid, dtb_pa */
void setup(uint32_t hartid, paddr_t dtb_pa)
{
  ...

  kmain();
}
```

### 코드 설명을 위한 주석
코드를 설명하는 주석은 코드가 무엇을 하는가 보다는 왜 이렇게 구현되었는가를 중심으로 설명합니다.  
그러나 C언어에 익숙하지 않은 사람이 이해하기 어려운 맥락이 있을 경우 어떤 코드인지 설명하는 것이 허용됩니다.  
