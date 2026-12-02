# STM32CubeIDE 免設定完整專案包 (STM32G474VET3 ServoBoot)

本專案已內建完整之 **CMSIS 暫存器定義**、**STM32G4xx LL 驅動標頭**、**`startup_stm32g474vetx.s` 啟動檔**、**`system_stm32g4xx.c` / `syscalls.c`**、**`.project` / `.cproject`** 與 **Dual-Bank 連結腳本**，無需額外透過 CubeMX 產生或複製驅動即可直接編譯。

---

## 一、一鍵匯入與編譯 (免額外設定)

1. 解壓縮 `stm32g474_servoboot_cubeide.tar`。
2. 開啟 **STM32CubeIDE** -> `File -> Import... -> General -> Existing Projects into Workspace`。
3. 選擇解壓縮後的 `stm32g474_servoboot` 資料夾並按下 **Finish**。
4. 直接點擊 **Build Project (`Ctrl+B`)**（Debug 與 Release 皆已預設 `-std=c11 -Wall -Wextra -Werror`、`USE_FULL_LL_DRIVER`、`STM32G474xx` 與 `ld/STM32G474VETx_BOOT.ld`），編譯完成即自動產出 `stm32g474_servoboot.elf` 與 `.bin`。

---

## 二、量產 Option Bytes 設定 (STM32CubeProgrammer)

燒錄 `stm32g474_servoboot.bin` 至 `0x0800 0000` 後，於 **STM32CubeProgrammer -> Option Bytes** 確認：
- **`DBANK = 1`**（512KB Dual-Bank 模式：Bank 1 Page 0~127，Bank 2 Page 128~255）
- **`WRP1A_STRT = 0x00`、`WRP1A_END = 0x0F`**（鎖定 Bank 1 Page 0~15 共 32KB Bootloader 區域硬體寫保護）

---

## 三、App 應用程式 (Slot A / Slot B) 搭配方式

1. **連結腳本**：Slot A (`0x0800 8000`) 使用 `ld/STM32G474VETx_SLOT_A.ld`；Slot B (`0x0804 0000`) 使用 `ld/STM32G474VETx_SLOT_B.ld`。
2. **中斷向量重映射**：App 專案 `main()` 開頭呼叫 `App_VerifyVectorBase(0x08008000)`（或於 `system_stm32g4xx.c` 設 `VECT_TAB_OFFSET`）。
3. **標頭與簽章**：將 `app_example/app_meta.c` 加入 App 專案，並於 App 專案 `Post-build steps` 加入：
   ```bash
   arm-none-eabi-objcopy -O binary "${BuildArtifactFileBaseName}.elf" "${BuildArtifactFileBaseName}.bin" && python3 "${workspace_loc:/stm32g474_servoboot/tools/cubeide_postbuild_sign.py}" "${BuildArtifactFileBaseName}.bin"
   ```
