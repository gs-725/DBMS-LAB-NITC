#include "OpenRelTable.h"

#include <cstring>
#include <cstdlib>


OpenRelTable::OpenRelTable() {

  // initialize relCache and attrCache with nullptr
  for (int i = 0; i < MAX_OPEN; ++i) {
    RelCacheTable::relCache[i] = nullptr;
    AttrCacheTable::attrCache[i] = nullptr;
  }

  /************ Setting up Relation Cache entries ************/
  // (we need to populate relation cache with entries for the relation catalog
  //  and attribute catalog.)

  /**** setting up Relation Catalog relation in the Relation Cache Table****/
  RecBuffer relCatBlock(RELCAT_BLOCK);

  Attribute relCatRecord[RELCAT_NO_ATTRS];
  relCatBlock.getRecord(relCatRecord, RELCAT_SLOTNUM_FOR_RELCAT);

  struct RelCacheEntry relCacheEntry;
  RelCacheTable::recordToRelCatEntry(relCatRecord, &relCacheEntry.relCatEntry);
  relCacheEntry.recId.block = RELCAT_BLOCK;
  relCacheEntry.recId.slot = RELCAT_SLOTNUM_FOR_RELCAT;

  // allocate this on the heap because we want it to persist outside this function
  RelCacheTable::relCache[RELCAT_RELID] = (struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));
  *(RelCacheTable::relCache[RELCAT_RELID]) = relCacheEntry;

  /**** setting up Attribute Catalog relation in the Relation Cache Table ****/

  // set up the relation cache entry for the attribute catalog similarly
  // from the record at RELCAT_SLOTNUM_FOR_ATTRCAT
  RecBuffer relCatBlock1(RELCAT_BLOCK);
  Attribute relCatRecord1[RELCAT_NO_ATTRS];
  relCatBlock.getRecord(relCatRecord1, RELCAT_SLOTNUM_FOR_ATTRCAT);
  struct RelCacheEntry attrRelCacheEntry;
  RelCacheTable::recordToRelCatEntry(relCatRecord1,&attrRelCacheEntry.relCatEntry);
  attrRelCacheEntry.recId.block= RELCAT_BLOCK;
  attrRelCacheEntry.recId.slot= RELCAT_SLOTNUM_FOR_ATTRCAT;

  // set the value at RelCacheTable::relCache[ATTRCAT_RELID]
  RelCacheTable::relCache[ATTRCAT_RELID] = (struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));
  *(RelCacheTable::relCache[ATTRCAT_RELID]) = attrRelCacheEntry;

//Exercise Q1 stage 3 set up Student relation by loading from disk
RecBuffer relCatBlock2(RELCAT_BLOCK);
Attribute relCatRecord2[RELCAT_NO_ATTRS];
struct RelCacheEntry studentRelCacheEntry;
for (int i = 0; i < SLOTMAP_SIZE_RELCAT_ATTRCAT; i++) {
    relCatBlock2.getRecord(relCatRecord2, i);
    if (strcmp(relCatRecord2[RELCAT_REL_NAME_INDEX].sVal, "Students") == 0) {
   
        studentRelCacheEntry.recId.slot = i;
        break;
    }
}

RelCacheTable::recordToRelCatEntry(relCatRecord2,&studentRelCacheEntry.relCatEntry);
studentRelCacheEntry.recId.block= RELCAT_BLOCK;
RelCacheTable::relCache[2] = (struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));
*(RelCacheTable::relCache[2]) = studentRelCacheEntry;

  /************ Setting up Attribute cache entries ************/
  // (we need to populate attribute cache with entries for the relation catalog
  //  and attribute catalog.)

  /**** setting up Relation Catalog relation in the Attribute Cache Table ****/
  RecBuffer attrCatBlock(ATTRCAT_BLOCK);

  Attribute attrCatRecord[ATTRCAT_NO_ATTRS];

  // iterate through all the attributes of the relation catalog and create a linked
  // list of AttrCacheEntry (slots 0 to 5)
  // for each of the entries, set
  //    attrCacheEntry.recId.block = ATTRCAT_BLOCK;
  //    attrCacheEntry.recId.slot = i   (0 to 5)
  //    and attrCacheEntry.next appropriately
  // NOTE: allocate each entry dynamically using malloc

  // set the next field in the last entry to nullptr
  AttrCacheEntry*head=nullptr;
      AttrCacheEntry*tail=nullptr;
    for(int i=0;i<6;i++){
      AttrCacheEntry*attrCacheEntry=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
      attrCatBlock.getRecord(attrCatRecord,i);
       AttrCacheTable::recordToAttrCatEntry(attrCatRecord,&attrCacheEntry->attrCatEntry);
         attrCacheEntry->recId.block=ATTRCAT_BLOCK;
           attrCacheEntry->recId.slot = i;
           attrCacheEntry->next=nullptr;
           if(head==nullptr){
            head=attrCacheEntry;
            tail=attrCacheEntry;
           }
           else{
           tail->next=attrCacheEntry;
            tail=attrCacheEntry;
           }
     }

  

  AttrCacheTable::attrCache[RELCAT_RELID] =head /* head of the linked list */;

  /**** setting up Attribute Catalog relation in the Attribute Cache Table ****/
	RecBuffer attrCatBlock1(ATTRCAT_BLOCK);
	Attribute attrCatRecord1[ATTRCAT_NO_ATTRS];
  // set up the attributes of the attribute cache similarly.
  // read slots 6-11 from attrCatBlock and initialise recId appropriately
	head=nullptr;
        tail=nullptr;
      for(int i=6;i<12;i++){
       AttrCacheEntry*attrCacheEntry=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
       attrCatBlock.getRecord(attrCatRecord1,i);
       AttrCacheTable::recordToAttrCatEntry(attrCatRecord1,&attrCacheEntry->attrCatEntry);
         attrCacheEntry->recId.block=ATTRCAT_BLOCK;
           attrCacheEntry->recId.slot = i;
           attrCacheEntry->next=nullptr;
           if(head==nullptr){
            head=attrCacheEntry;
            tail=attrCacheEntry;
           }
           else{
           tail->next=attrCacheEntry;
            tail=attrCacheEntry;
           }
         
      }
      
  // set the value at AttrCacheTable::attrCache[ATTRCAT_RELID]
  AttrCacheTable::attrCache[ATTRCAT_RELID]=head;
  //Exercise Q1 stage 3 set up Student relation attributes by loading from disk
      RecBuffer attrCatBlock2(ATTRCAT_BLOCK);
      Attribute attrCatRecord2[ATTRCAT_NO_ATTRS];
      head=nullptr;
      tail=nullptr;
   for (int i = 0; i < SLOTMAP_SIZE_RELCAT_ATTRCAT; i++) {
    attrCatBlock2.getRecord(attrCatRecord2, i);
    if (strcmp(attrCatRecord2[ATTRCAT_REL_NAME_INDEX].sVal, "Students") == 0) {
        AttrCacheEntry*attrCacheEntry=(AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
        attrCatBlock2.getRecord(attrCatRecord2,i);
        AttrCacheTable::recordToAttrCatEntry(attrCatRecord2,&attrCacheEntry->attrCatEntry);
          attrCacheEntry->recId.block=ATTRCAT_BLOCK;
            attrCacheEntry->recId.slot = i;
            attrCacheEntry->next=nullptr;
            if(head==nullptr){
              head=attrCacheEntry;
              tail=attrCacheEntry;
            }
            else{
            tail->next=attrCacheEntry;
              tail=attrCacheEntry;
            }
          
        }
   }
    AttrCacheTable::attrCache[2]=head;
    

  
}

OpenRelTable::~OpenRelTable() {
  // free all the memory that you allocated in the constructor
  /************ Free Relation Cache entries ************/
  for (int i = 0; i < MAX_OPEN; ++i) {
    if (RelCacheTable::relCache[i] != nullptr) {
      free(RelCacheTable::relCache[i]);
      RelCacheTable::relCache[i] = nullptr;
    }
  }
  /************ Free Attribute Cache entries ************/
  for (int i = 0; i < MAX_OPEN; ++i) {
    AttrCacheEntry* curr = AttrCacheTable::attrCache[i];
    while (curr != nullptr) {
      AttrCacheEntry* temp = curr;
      curr = curr->next;
      free(temp);
    }
    AttrCacheTable::attrCache[i] = nullptr;
  }
}

/* This function will open a relation having name `relName`.
Since we are currently only working with the relation and attribute catalog, we
will just hardcode it. In subsequent stages, we will loop through all the relations
and open the appropriate one.
*/
int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {

  // if relname is RELCAT_RELNAME, return RELCAT_RELID
  if (strcmp(relName, RELCAT_RELNAME) == 0) {
    return RELCAT_RELID;
  }
  // if relname is ATTRCAT_RELNAME, return ATTRCAT_RELID
  else if (strcmp(relName, ATTRCAT_RELNAME) == 0) {
    return ATTRCAT_RELID;
  }
  else if(strcmp(relName, "Students")==0){ /*for stage4 exercise q1*/
    return 2; 
  }
  // else 

  return E_RELNOTOPEN;
}