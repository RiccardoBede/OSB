#ifndef FS_H
#define FS_H
typedef enum {
	PARTIZIONE_NORMALE = 0xd0,
	INDIRIZZO_PARTIZIONE = 0xda
}TIPO_PARTIZIONE;

typedef enum {
	FIRMA_INODE= 0xe0,
	ELEMENTO_INODE = 0x1e,
	SEPARATORE_ELEMENTO_INODE = 0x8e
}TIPO_INODE;

typedef struct{
	char nomeFile[16];
	unsigned long long int posizione_relativa_file;
	unsigned long long int grandezza_blocchi;
}CAMPO_INODE __attribute__((packed));

void ripara_fs();
bool disco_inizializzato();
void crea_bitmap (DISCO_MONTATO);
void crea_partizione (DISCO_MONTATO, unsigned long long int, unsigned long long int, TIPO_PARTIZIONE);
bool crea_tabella_inode (DISCO_MONTATO);
unsigned long long int blocco_libero (DISCO_MONTATO);
bool aggiungi_inode (DISCO_MONTATO, CAMPO_INODE);
void INIT_fs (DISCO_MONTATO);

#endif
