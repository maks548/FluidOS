#include "installer.h"
#include "ata.h"
#include "interrupts.h"

#define PART_START 2048u
#define PART_SECTORS 32768u
#define FAT_SECTORS 128u
#define ROOT_START (1u + 2u * FAT_SECTORS)
#define DATA_START (ROOT_START + 32u)
#define TARGET_SECTORS 65536u
extern const uint8_t installer_efi_start[], installer_efi_end[];
static const char config[] = "timeout: 3\ndefault_entry: FluidOS\n\n/FluidOS\n    protocol: limine\n    path: boot():/boot/kernel.elf\n";
static const uint8_t *kernel_data;
static uint64_t kernel_size;
static uint8_t sector[512];

void installer_init(const struct limine_executable_file_response *kernel) {
    if (kernel && kernel->executable_file) {
        kernel_data = kernel->executable_file->address;
        kernel_size = kernel->executable_file->size;
    }
}
static void clear(void) { for (unsigned int i = 0; i < 512; ++i) sector[i] = 0; }
static void u16(unsigned int p, uint16_t n) { sector[p] = n; sector[p+1] = n >> 8; }
static void u32(unsigned int p, uint32_t n) { u16(p, n); u16(p+2, n >> 16); }
static void signature(void) { sector[510] = 0x55; sector[511] = 0xaa; }
static void bytes(unsigned int p, const char *s, unsigned int n) {
    for (unsigned int i = 0; i < n; ++i) sector[p+i] = (uint8_t)s[i];
}
static int write_part(uint32_t relative) { return ata_write(PART_START + relative, sector); }
static uint32_t cluster_sector(uint32_t cluster) { return DATA_START + cluster - 2; }
static void entry(unsigned int p, const char *name, uint8_t attr, uint16_t cluster, uint32_t size) {
    bytes(p, name, 11); sector[p+11] = attr;
    u16(p+26, cluster); u32(p+28, size);
    u16(p+16, 0x5821); u16(p+18, 0x5821); u16(p+24, 0x5821);
}
static uint8_t short_checksum(const char *name) {
    uint8_t sum = 0;
    for (unsigned int i = 0; i < 11; ++i)
        sum = (uint8_t)(((sum & 1) << 7) + (sum >> 1) + (uint8_t)name[i]);
    return sum;
}
static void config_long_name(unsigned int p) {
    static const char name[] = "limine.conf";
    static const unsigned int positions[] = {1,3,5,7,9,14,16,18,20,22,24,28,30};
    sector[p] = 0x41; sector[p+11] = 0x0f;
    sector[p+13] = short_checksum("LIMINE~1CON");
    for (unsigned int i = 0; i < 13; ++i)
        u16(p + positions[i], i < sizeof(name) - 1 ? (uint8_t)name[i] :
            i == sizeof(name) - 1 ? 0 : 0xffff);
}
static uint16_t chain_entry(uint32_t c, uint32_t first_efi, uint32_t efi_count,
                            uint32_t cfg, uint32_t first_kernel, uint32_t kernel_count) {
    if (c == 0) return 0xfff8;
    if (c == 1 || (c >= 2 && c <= 4) || c == cfg) return 0xffff;
    if (c >= first_efi && c < first_efi + efi_count)
        return c + 1 == first_efi + efi_count ? 0xffff : (uint16_t)(c+1);
    if (c >= first_kernel && c < first_kernel + kernel_count)
        return c + 1 == first_kernel + kernel_count ? 0xffff : (uint16_t)(c+1);
    return 0;
}
static int write_file(uint32_t cluster, const uint8_t *data, uint32_t size) {
    uint32_t offset = 0;
    while (offset < size) {
        clear();
        for (unsigned int i = 0; i < 512 && offset < size; ++i) sector[i] = data[offset++];
        if (!write_part(cluster_sector(cluster++))) return 0;
    }
    return 1;
}
static int install_disk(void) {
    uint64_t efi_size64 = (uint64_t)(installer_efi_end - installer_efi_start);
    if (!kernel_data || !kernel_size || kernel_size > 8000000 || !efi_size64 || efi_size64 > 8000000)
        return 0;
    uint32_t efi_size = (uint32_t)efi_size64, ksize = (uint32_t)kernel_size;
    uint32_t efi_count = (efi_size + 511) / 512, kernel_count = (ksize + 511) / 512;
    uint32_t efi = 5, cfg = efi + efi_count, k = cfg + 1;
    if (k + kernel_count >= PART_SECTORS - DATA_START + 2) return 0;
    clear();
    sector[0] = 0xeb; sector[1] = 0x3c; sector[2] = 0x90; bytes(3, "FLUIDOS ", 8);
    u16(11, 512); sector[13] = 1; u16(14, 1); sector[16] = 2;
    u16(17, 512); u16(19, PART_SECTORS); sector[21] = 0xf8;
    u16(22, FAT_SECTORS); u16(24, 63); u16(26, 16); u32(28, PART_START);
    sector[36] = 0x80; sector[38] = 0x29; u32(39, 0x464c5549);
    bytes(43, "FLUIDOS    ", 11); bytes(54, "FAT16   ", 8); signature();
    if (!write_part(0)) return 0;
    for (uint32_t f = 0; f < FAT_SECTORS; ++f) {
        clear();
        for (unsigned int i = 0; i < 256; ++i)
            u16(i*2, chain_entry(f*256+i, efi, efi_count, cfg, k, kernel_count));
        if (!write_part(1+f) || !write_part(1+FAT_SECTORS+f)) return 0;
    }
    for (unsigned int i = 0; i < 32; ++i) {
        clear();
        if (!i) {
            entry(0, "EFI        ", 0x10, 2, 0);
            entry(32, "BOOT       ", 0x10, 4, 0);
            config_long_name(64);
            entry(96, "LIMINE~1CON", 0x20, cfg, sizeof(config)-1);
        }
        if (!write_part(ROOT_START+i)) return 0;
    }
    clear(); entry(0, ".          ", 0x10, 2, 0); entry(32, "..         ", 0x10, 0, 0);
    entry(64, "BOOT       ", 0x10, 3, 0);
    if (!write_part(cluster_sector(2))) return 0;
    clear(); entry(0, ".          ", 0x10, 3, 0); entry(32, "..         ", 0x10, 2, 0);
    entry(64, "BOOTX64 EFI", 0x20, efi, efi_size);
    if (!write_part(cluster_sector(3))) return 0;
    clear(); entry(0, ".          ", 0x10, 4, 0); entry(32, "..         ", 0x10, 0, 0);
    entry(64, "KERNEL  ELF", 0x20, k, ksize);
    if (!write_part(cluster_sector(4))) return 0;
    if (!write_file(efi, installer_efi_start, efi_size) ||
        !write_file(cfg, (const uint8_t *)config, sizeof(config)-1) ||
        !write_file(k, kernel_data, ksize) || !ata_flush()) return 0;
    /* Commit the partition table only after the filesystem has been flushed. */
    clear();
    sector[446] = 0x80; sector[447] = 0xfe; sector[448] = 0xff; sector[449] = 0xff;
    sector[450] = 0xef; sector[451] = 0xfe; sector[452] = 0xff; sector[453] = 0xff;
    u32(454, PART_START); u32(458, PART_SECTORS); signature();
    return ata_write(0, sector) && ata_flush();
}
void installer_command(tty_t *tty, const char *args) {
    const char confirm[] = "confirm";
    unsigned int i = 0;
    while (confirm[i] && args[i] == confirm[i]) ++i;
    if (confirm[i] || args[i]) {
        tty_write(tty, "FluidOS installer\nTarget: dedicated QEMU install disk.\n");
        tty_write(tty, "Creates a bootable UEFI FAT volume on a blank marked target.\n");
        tty_write(tty, "Type install confirm to start.\n");
        return;
    }
    tty_write(tty, "Checking dedicated install target...\n");
    int ok = ata_select_install_target() && ata_sector_count() == TARGET_SECTORS &&
             ata_read(0, sector);
    const char marker[] = "FLUIDINSTALLTARGET";
    for (unsigned int j = 0; ok && j < sizeof(marker)-1; ++j)
        if (sector[j] != (uint8_t)marker[j]) ok = 0;
    if (!ok) tty_write(tty, "Target missing, already installed, or not marked. Nothing written.\n");
    else if (install_disk()) {
        tty_write(tty, "Installation complete. Boot with run-qemu.ps1 -BootInstalled.\n");
        kernel_log("Virtual disk installation complete\n");
    }
    else tty_write(tty, "Installation failed. Target may contain partial files.\n");
    (void)ata_init(); /* Restore the data disk for filesystem operations. */
}
