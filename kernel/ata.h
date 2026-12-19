#ifndef FLUIDOS_ATA_H
#define FLUIDOS_ATA_H
#include <stdint.h>
int ata_init(void);
int ata_select_install_target(void);
uint32_t ata_sector_count(void);
int ata_read(uint32_t lba, void *buffer);
int ata_write(uint32_t lba, const void *buffer);
int ata_flush(void);
#endif
