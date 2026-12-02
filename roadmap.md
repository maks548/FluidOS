# 🖥️ Roadmap: Jak nauczyć się pisać własny system operacyjny na x86

> Cel: zrozumieć **jak wszystko działa** — od włączenia komputera, przez bootloader, aż po działające procesy w userspace.

---

## 📌 Jak korzystać z tego roadmapu

- Idź **etapami**, nie czytaj wszystkiego na zapas.
- Po każdym etapie testuj w **QEMU** — błędy w OS dev to zwykle natychmiastowy restart bez komunikatu, więc małe kroki = mniej frustracji.
- Trzymaj kod w Gicie, commituj po każdym działającym kroku.
- **[OSDev Wiki](https://wiki.osdev.org/)** będzie twoim towarzyszem na każdym etapie — wracaj tam ciągle, to biblia tej dziedziny. Jest też nowszy mirror społecznościowy: **[osdev.wiki](https://osdev.wiki/wiki/Main_Page)**.
- Społeczność: **[forum.osdev.org](https://forum.osdev.org/)** — szukaj przed zadaniem pytania, większość problemów była już opisana.

---

## Etap 0: Fundamenty (przed pisaniem kodu OS-a)

Musisz ogarniać:
- Język **C** (wskaźniki, pamięć, struktury, wskaźniki na funkcje)
- Podstawy **asemblera x86/x86-64**
- Architekturę komputera (CPU, RAM, przerwania, pamięć fizyczna vs wirtualna)
- Systemy liczbowe i operacje bitowe (hex, bin — będziesz w tym żył)
- Podstawy Makefile i Gita

### 📚 Zasoby
- [Learn C - learn-c.org](https://www.learn-c.org/) – interaktywny kurs C
- [x86 Assembly Guide (Stanford CS)](https://flint.cs.yale.edu/cs421/papers/x86-asm/asm.html) – dobre wprowadzenie do asemblera
- [Nand2Tetris](https://www.nand2tetris.org/) – kurs "od bramki logicznej do systemu operacyjnego", świetny do zbudowania intuicji
- [CS:APP – Computer Systems: A Programmer's Perspective](https://csapp.cs.cmu.edu/) – książka/kurs, must-have do zrozumienia architektury

---

## Etap 1: Środowisko i narzędzia

- **QEMU** – emulator do testowania OS-a bez ryzyka dla realnego sprzętu
- **GDB** – debugowanie kodu bare-metal (QEMU wspiera zdalny debug przez GDB)
- **NASM** / **GAS** – asembler
- **Cross-compiler** (`i686-elf-gcc` lub `x86_64-elf-gcc`) – kompilator C nie zakładający istnienia hosta
- Linker scripty (`.ld`) – kontrola układu pamięci binarki

### 📚 Zasoby
- [OSDev Wiki: Setting Up a GCC Cross-Compiler](https://wiki.osdev.org/GCC_Cross-Compiler) – obowiązkowy pierwszy przystanek
- [QEMU Documentation](https://www.qemu.org/docs/master/) 
- [OSDev Wiki: Bare Bones](https://wiki.osdev.org/Bare_Bones) – napisanie pierwszego minimalnego kernela w C z GRUB-em

---

## Etap 2: Proces bootowania

Zrozum zanim zaczniesz kodować:
- BIOS vs UEFI
- **MBR** (Master Boot Record) – pierwsze 512 bajtów dysku, sygnatura `0xAA55`
- Tryby procesora: **Real Mode (16-bit)** → **Protected Mode (32-bit)** → **Long Mode (64-bit)**
- **GRUB i Multiboot** – pozwala ominąć pisanie własnego bootloadera na start (polecane dla początkujących)

**Projekt praktyczny:** minimalny bootloader w asemblerze lądujący w real mode, wypisujący tekst przez `int 0x10`, potem ręczne przejście do protected mode (GDT + bit PE w CR0).

### 📚 Zasoby
- [OSDev Wiki: Rolling Your Own Bootloader](https://wiki.osdev.org/Rolling_Your_Own_Bootloader) – teoria pisania własnego bootloadera
- [OSDev Wiki: Writing a bootloader](https://wiki.osdev.org/Writing_A_Bootloader)
- [The Little Book About OS Development](https://littleosbook.github.io/) – darmowa, krótka i bardzo przystępna książka krok po kroku
- [Independent Software – Writing Your Own Toy Operating System](http://www.independent-software.com/writing-your-own-toy-operating-system) – seria tutoriali o bootloaderze i przejściu do protected mode
- [Bona Fide OS Development (osdever.net)](http://www.osdever.net/tutorials/) – zbiór klasycznych tutoriali
- 🎥 [Write Your Own Operating System – playlist (YouTube, "Lotus")](https://www.youtube.com/playlist?list=PLHh55M_Kq4OApWScZyPl5HhgsTJS9MZ6M) – wideo krok po kroku dla wzrokowców

---

## Etap 3: Przejście do kernela w C

- **GDT** (Global Descriptor Table) – segmentacja pamięci
- Wywoływanie funkcji C z asemblera (ABI, konwencje wywołań)
- **VGA text mode** – pisanie na ekran przez pamięć pod `0xB8000`

**Projekt:** "Hello World" kernela – GRUB (lub własny bootloader) ładuje `kernel.bin`, kernel w C pisze tekst na ekran.

### 📚 Zasoby
- [OSDev Wiki: Bare Bones](https://wiki.osdev.org/Bare_Bones) (ponownie – teraz w praktyce)
- [OSDev Wiki: Meaty Skeleton](https://wiki.osdev.org/Meaty_Skeleton) – rozszerzenie Bare Bones o sensowną strukturę projektu
- [Kernel 101 – Let's write a Kernel (Arjun Sreedharan)](http://arjunsreedharan.org/post/82710718100/kernel-101-lets-write-a-kernel)
- [A step by step tutorial (BrokenThorn)](http://www.brokenthorn.com/Resources/OSDevIndex.html) – bardzo szczegółowy, klasyczny tutorial

---

## Etap 4: Przerwania i obsługa procesora

- **IDT** (Interrupt Descriptor Table)
- **PIC (8259)** i/lub **APIC**
- Obsługa wyjątków CPU (division by zero, page fault itd.)
- Przerwania sprzętowe – **timer (PIT)**, **klawiatura**

**Projekt:** kernel reagujący na klawiaturę (echo znaków) i timer (licznik tyknięć).

### 📚 Zasoby
- [OSDev Wiki: Interrupts](https://wiki.osdev.org/Interrupts)
- [OSDev Wiki: Interrupt Descriptor Table](https://wiki.osdev.org/Interrupt_Descriptor_Table)
- [OSDev Wiki: 8259 PIC](https://wiki.osdev.org/8259_PIC)
- [OSDev Wiki: PS/2 Keyboard](https://wiki.osdev.org/PS/2_Keyboard)

---

## Etap 5: Zarządzanie pamięcią

- **Paging** – tablice stron, pamięć wirtualna
- **Physical Memory Manager** (bitmap/stack allocator)
- **Virtual Memory Manager** – mapowanie stron
- **Heap allocator** – własny `malloc`/`free` (zacznij od bump allocatora, potem np. slab)

To jeden z trudniejszych, ale kluczowych etapów.

### 📚 Zasoby
- [OSDev Wiki: Paging](https://wiki.osdev.org/Paging)
- [OSDev Wiki: Memory Management](https://wiki.osdev.org/Memory_Management)
- [OSDev Wiki: Writing a Memory Manager](https://wiki.osdev.org/Writing_a_memory_manager)

---

## Etap 6: Wielozadaniowość

- Procesy i wątki (struktura PCB)
- **Context switching** – zapis/odczyt rejestrów i stosu
- Scheduler (zacznij od round-robin)
- **Ring 0 / Ring 3** – tryb jądra vs użytkownika, `syscall`/`int 0x80`

### 📚 Zasoby
- [OSDev Wiki: Multitasking Systems](https://wiki.osdev.org/Category:Multitasking)
- [OSDev Wiki: Context Switching](https://wiki.osdev.org/Context_Switching)
- [OSDev Wiki: Getting to Ring 3](https://wiki.osdev.org/Getting_to_Ring_3)

---

## Etap 7: System plików i I/O

- Sterowniki: **ATA/AHCI**, system plików (własny lub dobrze udokumentowany **FAT32**)
- **VFS** (Virtual File System) – abstrakcja nad różnymi systemami plików
- Ładowanie i uruchamianie programów w formacie **ELF**

### 📚 Zasoby
- [OSDev Wiki: ATA PIO Mode](https://wiki.osdev.org/ATA_PIO_Mode)
- [OSDev Wiki: FAT](https://wiki.osdev.org/FAT)
- [OSDev Wiki: ELF](https://wiki.osdev.org/ELF)
- [OSDev Wiki: VFS](https://wiki.osdev.org/VFS)

---

## Etap 8: Userspace i syscalle

- Pełne wywołania systemowe (`read`, `write`, `fork`/`exec`, `exit`)
- Pierwszy program uruchamiany w trybie użytkownika
- Minimalna własna **libc**

### 📚 Zasoby
- [OSDev Wiki: System Calls](https://wiki.osdev.org/System_Calls)
- [xv6 (MIT)](https://pdos.csail.mit.edu/6.828/2021/xv6.html) – prosty, w pełni czytelny Unix-like OS edukacyjny wraz z **[book-rev11.pdf](https://pdos.csail.mit.edu/6.828/2021/xv6/book-riscv-rev3.pdf)** – czytanie tego kodu to jedna z najlepszych rzeczy, jakie możesz zrobić na tym etapie
- [MIT 6.828 / 6.S081 – Operating System Engineering](https://pdos.csail.mit.edu/6.828/2021/schedule.html) – pełny kurs uniwersytecki z wykładami i labami

---

## Etap 9: Dalej, jeśli chcesz kontynuować

- SMP (wielordzeniowość)
- Sterowniki sieciowe (karta sieciowa, stos TCP/IP)
- Framebuffer graphics / prosty GUI
- ACPI (zarządzanie zasilaniem, wykrywanie sprzętu)
- Własny shell i proste programy userspace

### 📚 Projekty referencyjne do czytania kodu
- [xv6](https://github.com/mit-pdos/xv6-public) – edukacyjny Unix z MIT
- [ToaruOS](https://github.com/klange/toaruos) – hobbystyczny OS z pełnym GUI, bardzo dobrze opisany blog autora
- [SerenityOS](https://github.com/SerenityOS/serenity) – duży, aktywny projekt hobbystyczny z Unix-like designem
- [Limine Bare Bones](https://wiki.osdev.org/Limine_Bare_Bones) – jeśli chcesz od razu celować w 64-bit higher-half kernel z nowoczesnym bootloaderem

---

## 📖 Kluczowe książki i dokumentacja (wracaj do nich ciągle)

- **[Intel 64 and IA-32 Architectures Software Developer Manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html)** – ostateczne źródło prawdy o x86 (trudne, ale nieodzowne przy pagingu/przerwaniach)
- **[AMD64 Architecture Programmer's Manual](https://www.amd.com/en/support/tech-docs/amd64-architecture-programmers-manual-volumes-1-5)**
- **[Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/)** – darmowa książka online, teoria OS niezależna od x86 (procesy, pamięć, systemy plików) – świetne uzupełnienie praktyki
- **[The Little Book About OS Development](https://littleosbook.github.io/)**

---

## 💬 Społeczność i pomoc

- [OSDev Forum](https://forum.osdev.org/) – najważniejsze miejsce do zadawania pytań
- [r/osdev (Reddit)](https://www.reddit.com/r/osdev/)
- [OSDev Discord](https://wiki.osdev.org/Discord) (link na wiki OSDev)

---

## ✅ Praktyczna rada na koniec

1. Nie czytaj wszystkiego na zapas — buduj etapami.
2. Testuj w QEMU po **każdym** kroku, nie po całym etapie.
3. Commituj do Gita po każdej działającej rzeczy — łatwo się cofnąć, gdy coś zepsujesz.
4. Gdy utkniesz: OSDev Wiki → forum → czytanie kodu xv6/ToaruOS, w tej kolejności.
