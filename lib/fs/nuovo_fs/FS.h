#ifndef FS_H
#define FS_H
typedef enum {
	PARTIZIONE_NORMALE = 0xd0,
	INDIRIZZO_PARTIZIONE = 0xda
}TIPO_PARTIZIONE;

void ripara_fs();
bool disco_inizializzato();
void crea_bitmap (DISCO_MONTATO);
void crea_partizione (DISCO_MONTATO, unsigned long long int, unsigned long long int, TIPO_PARTIZIONE);
bool crea_tabella_inode (DISCO_MONTATO);
void aggiungi_inode (DISCO_MONTATO);
void INIT_fs (DISCO_MONTATO);

#endif
