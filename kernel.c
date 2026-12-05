#include "lib/io.h"
#include "lib/io_interrup.h"

#include "lib/utils/conversioni.h"
#include "lib/utils/math.h"
#include "lib/utils/string.h"



#include "lib/kernel/panic.h"
#include "lib/kernel/reboot.h"
#include "lib/kernel/timer.h"
#include "lib/kernel/CMOS.h"
#include "lib/kernel/PCI.h"
#include "lib/kernel/CPU.h"

#include "lib/kernel/UART.h"

#include "lib/alloc/allocatore.h"


#include "lib/fs/selettore_unita.h"
#include "lib/fs/io_settore.h"

struct{
	char *tipo_filesystem;
	bool visualizza_msg_allocatore;
	unsigned long int ultimo_settore_scritto_lba28;
	
	unsigned long int ultimo_settore_scritto_lba48_mrb;
	unsigned long int ultimo_settore_scritto_lba48_lrb;
}info_settore;

#include "lib/fs/settore_info.h"
#include "lib/fs/filesystem.h"

#include "lib/cli/shell.h"

#include "lib/fs/nuovo_fs/FS.h"

void main (){
	clear();
//	startVGA();

	infoAlloc();

	//int *a = (int *)alloc(3);
	//free(a);

	unsigned int tipo_disco = tipo_unita_montata();
	/*char buffer[512];
	input(buffer, 0x1c, sizeof(buffer), VGA_TEXT_BIANCO_NERO);	
	scrivi_settore(0x01, 9, buffer, 0x00);*/

	printchar('\n' ,VGA_TEXT_BIANCO_NERO);
	
	/*if (!cerca_settore_info(tipo_disco)){
		info_settore.tipo_filesystem = "seq";
		info_settore.visualizza_msg_allocatore = true;
		info_settore.ultimo_settore_scritto_lba28 = 10;
		info_settore.ultimo_settore_scritto_lba48_mrb = 0;
		info_settore.ultimo_settore_scritto_lba48_lrb = 100;

		crea_settore_info(tipo_disco);
	}*/
//	crea_bitmap();	
	//char buffer[10] = "ciao";
	//scrivi_settore(0x01, 1, buffer, 0xbb);
	
	/*for(;;){
		clear();
		printint(cerca_settore_libero(0, 0, 0), VGA_TEXT_BIANCO_NERO);
		char buffers[2];
		input(buffers, 0x1c, sizeof(buffers), VGA_TEXT_BIANCO_NERO);
		char buffer[512];
		input(buffer, 0x1c, sizeof(buffer), VGA_TEXT_BIANCO_NERO);
		crea_file(0xbb, "file.txt", buffer);
	}*/

	/*char buffer[512];
	input(buffer, 0x1c, sizeof(buffer), VGA_TEXT_BIANCO_NERO);
	crea_file(0xbb, "file.txt", buffer);*/
	/*print(settore, VGA_TEXT_BIANCO_NERO);*/

	/*scrivi_settore(0x01, 1, "ciao", 0xbb);
	char buffer_l[512];
	while (1){
		leggi_settore(0x01, 1, buffer_l, sizeof(buffer_l));
		print(buffer_l, VGA_TEXT_BIANCO_NERO);
		char buffers[2];
		input(buffers, 0x1c, sizeof(buffers), VGA_TEXT_BIANCO_NERO);
	}*/
//	printint('\n', VGA_TEXT_BIANCO_NERO);
//	printint(cerca_file(0xbb, "file\0"), VGA_TEXT_BIANCO_NERO);

	data_ora();

	printchar('\n', VGA_TEXT_BIANCO_NERO);

	/*outl(0xcf8, 0x80000000);
	stampa_num_in_bin(inl(0xcfc), VGA_TEXT_BIANCO_NERO);

	printchar('\n', VGA_TEXT_BIANCO_NERO);

	outl(0xcf8, (1 << 31) | (0 << 16) | (0 << 11) | (0 << 8) | (0x00 & 0xfc));
	printhex(inl(0xcfc) >> 16, VGA_TEXT_BIANCO_NERO);*/

	lista_pci();	

	/*while (1){
		print("0x", VGA_TEXT_BIANCO_NERO);
		printhex(inputNoInterrup(), VGA_TEXT_BIANCO_NERO);
	}*/

	//if (init_com(0x3f8, 0, 3)){
	//	terminale_uart_rw(0x3f8);
	//}

	//printint(cerca_file(0xbb, "file"), VGA_TEXT_BIANCO_NERO);
	/*while (1){
		unsigned long int seed = cicloCPU_32();
		printhex(seed, VGA_TEXT_BIANCO_NERO);
		printint(seed /= 10, VGA_TEXT_GIALLO_CHIARO_GIALLO);
		printint(seed % 257, VGA_TEXT_VERDE_CHIARO_VERDE);
		printchar('\n', VGA_TEXT_BIANCO_NERO);
		wait(1);
	}*/
	/*clear();
	while (1){
		for (int cc = 0; cc < 2000; cc++){
			unsigned long int seed = cicloCPU_32();
			//printcharat((seed % 0xff), (seed % 2001), (seed % 0xf+1));	
		}
		__asm__("nop");
		//wait(2);
		if (inputNoInterrup() == 0x01){	break;}
	}*/

	//TEST PER FILESYSTEM	
/*	crea_bitmap(0x01);
	crea_partizione(0x01, 100000, 100300, 0xd0);
	crea_partizione(0x01, 100301, 100500, 0xd0);
	crea_tabella_inode(0x01);
	CAMPO_INODE campo = {"file", 100001, 4};
	aggiungi_inode(0x01, campo);*/

	while (1){
		char buffer[128];
		printchar('#', VGA_TEXT_BIANCO_NERO);
		input(buffer, 0x1c, sizeof(buffer), VGA_TEXT_BIANCO_NERO);
		CLIparser(buffer);
	}

	while(1){	
		panic("Errore Fatale!");
		__asm__("hlt");
	};
}
