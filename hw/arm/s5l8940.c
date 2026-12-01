/*
 * Apple S5L8940 (A5), iPhone 4S N94AP — initial machine bring-up skeleton.
 *
 * Provides the iPhone-4S machine type, Cortex-A9 SMP CPUs, 512 MiB DRAM at
 * 0x80000000, and the standard kboot/nand/baseband machine properties expected
 * by LightTouch. SoC MMIO peripherals (interrupt controller, PMGR, GPIO,
 * PA Semi I2C, NAND, DisplayPipe, USB, baseband) require bring-up from the
 * N94AP DeviceTree before an iOS kernel can boot.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qemu/osdep.h"
#include "qapi/error.h"
#include "qemu/error-report.h"
#include "qapi/visitor.h"
#include "hw/core/boards.h"
#include "hw/core/qdev-properties.h"
#include "hw/arm/boot.h"
#include "hw/arm/machines-qom.h"
#include "system/address-spaces.h"
#include "target/arm/cpu.h"

#define TYPE_S5L8940_MACHINE MACHINE_TYPE_NAME("iPhone-4S")
OBJECT_DECLARE_SIMPLE_TYPE(S5L8940State, S5L8940_MACHINE)

#define A5_RAM_BASE 0x80000000ULL
#define A5_RAM_SIZE 0x20000000ULL

/* Verified from N94AP iOS 6.1.3 (10B329) DeviceTree: arm-io ranges 0x0 -> 0x30000000 (size 0x10000000) */
#define A5_ARM_IO_BASE       0x30000000ULL
#define A5_AIC_BASE          (A5_ARM_IO_BASE + 0x0f200000ULL)
#define A5_GPIO_BASE         (A5_ARM_IO_BASE + 0x0fa00000ULL) /* irq 119 */
#define A5_PMGR_BASE         (A5_ARM_IO_BASE + 0x0f100000ULL)
#define A5_WDT_BASE          (A5_ARM_IO_BASE + 0x0f103020ULL) /* irq 4 */
#define A5_FMI0_BASE         (A5_ARM_IO_BASE + 0x01200000ULL) /* irqs 33, 34 */
#define A5_SPI1_BASE         (A5_ARM_IO_BASE + 0x02100000ULL) /* irq 29 (multi-touch,n94) */
#define A5_UART0_BASE        (A5_ARM_IO_BASE + 0x02500000ULL) /* irq 21 */
#define A5_I2C0_BASE         (A5_ARM_IO_BASE + 0x03200000ULL) /* irq 18 (d1881, cs42l63, ts3a8235) */
#define A5_I2C1_BASE         (A5_ARM_IO_BASE + 0x03300000ULL) /* irq 19 (akm8975b, tsl2581) */
#define A5_I2C2_BASE         (A5_ARM_IO_BASE + 0x03400000ULL) /* irq 20 (lis331dlh, ap3gdl) */
#define A5_CDMA_BASE         (A5_ARM_IO_BASE + 0x07000000ULL) /* irqs 51..62 */
#define A5_CLCD_BASE         (A5_ARM_IO_BASE + 0x0a100000ULL) /* irqs 43, 42 */
#define A5_MIPI_DSIM_BASE    (A5_ARM_IO_BASE + 0x09500000ULL) /* irq 41 */
#define A5_USB_COMPLEX_BASE  (A5_ARM_IO_BASE + 0x0f108000ULL)

struct S5L8940State {
    MachineState parent_obj;
    MemoryRegion ram;
    char *kboot;
    char *nand;
    char *nand_overlay;
    char *usb_tcp_addr;
    bool baseband;
};

static char *a5_get_kboot(Object *obj, Error **errp)
{
    return g_strdup(S5L8940_MACHINE(obj)->kboot);
}

static void a5_set_kboot(Object *obj, const char *value, Error **errp)
{
    S5L8940State *s = S5L8940_MACHINE(obj);
    g_free(s->kboot);
    s->kboot = g_strdup(value);
}

static char *a5_get_nand(Object *obj, Error **errp)
{
    return g_strdup(S5L8940_MACHINE(obj)->nand);
}

static void a5_set_nand(Object *obj, const char *value, Error **errp)
{
    S5L8940State *s = S5L8940_MACHINE(obj);
    g_free(s->nand);
    s->nand = g_strdup(value);
}

static char *a5_get_nand_overlay(Object *obj, Error **errp)
{
    return g_strdup(S5L8940_MACHINE(obj)->nand_overlay);
}

static void a5_set_nand_overlay(Object *obj, const char *value, Error **errp)
{
    S5L8940State *s = S5L8940_MACHINE(obj);
    g_free(s->nand_overlay);
    s->nand_overlay = g_strdup(value);
}

static char *a5_get_usb_tcp_addr(Object *obj, Error **errp)
{
    return g_strdup(S5L8940_MACHINE(obj)->usb_tcp_addr);
}

static void a5_set_usb_tcp_addr(Object *obj, const char *value, Error **errp)
{
    S5L8940State *s = S5L8940_MACHINE(obj);
    g_free(s->usb_tcp_addr);
    s->usb_tcp_addr = g_strdup(value);
}

static bool a5_get_baseband(Object *obj, Error **errp)
{
    return S5L8940_MACHINE(obj)->baseband;
}

static void a5_set_baseband(Object *obj, bool value, Error **errp)
{
    S5L8940_MACHINE(obj)->baseband = value;
}

static void a5_init(MachineState *machine)
{
    S5L8940State *s = S5L8940_MACHINE(machine);
    MemoryRegion *sysmem = get_system_memory();

    memory_region_init_ram(&s->ram, OBJECT(machine), "s5l8940.ram",
                           A5_RAM_SIZE, &error_fatal);
    memory_region_add_subregion(sysmem, A5_RAM_BASE, &s->ram);

    for (unsigned int i = 0; i < machine->smp.cpus; i++) {
        Object *cpuobj = object_new(machine->cpu_type);
        qdev_realize(DEVICE(cpuobj), NULL, &error_fatal);
    }

    if (s->kboot && *s->kboot) {
        error_report("s5l8940: kboot loading is not yet implemented "
                     "(SoC peripherals pending N94AP DeviceTree bring-up)");
    }
}

static void a5_class_init(ObjectClass *klass, const void *data)
{
    MachineClass *mc = MACHINE_CLASS(klass);
    mc->desc = "iPhone 4S (N94AP, S5L8940/A5)";
    mc->init = a5_init;
    mc->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-a9");
    mc->default_cpus = 2;
    mc->max_cpus = 2;
    mc->minimum_page_bits = 12;
    mc->default_ram_size = A5_RAM_SIZE;

    object_class_property_add_str(klass, "kboot", a5_get_kboot, a5_set_kboot);
    object_class_property_add_str(klass, "nand", a5_get_nand, a5_set_nand);
    object_class_property_add_str(klass, "nand-overlay", a5_get_nand_overlay,
                                  a5_set_nand_overlay);
    object_class_property_add_str(klass, "usb-tcp-addr", a5_get_usb_tcp_addr,
                                  a5_set_usb_tcp_addr);
    object_class_property_add_bool(klass, "baseband", a5_get_baseband,
                                   a5_set_baseband);
}

static void a5_instance_finalize(Object *obj)
{
    S5L8940State *s = S5L8940_MACHINE(obj);
    g_free(s->kboot);
    g_free(s->nand);
    g_free(s->nand_overlay);
    g_free(s->usb_tcp_addr);
}

static const TypeInfo a5_machine = {
    .name = TYPE_S5L8940_MACHINE,
    .parent = TYPE_MACHINE,
    .interfaces = arm_machine_interfaces,
    .instance_size = sizeof(S5L8940State),
    .class_init = a5_class_init,
    .instance_finalize = a5_instance_finalize,
};

static void a5_register_types(void)
{
    type_register_static(&a5_machine);
}
type_init(a5_register_types)
