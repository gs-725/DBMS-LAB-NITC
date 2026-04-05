#include "OpenRelTable.h"

#include <cstring>
#include <cstdlib>
#include<bits/stdc++.h>
#include <iostream>


OpenRelTableMetaInfo OpenRelTable::tableMetaInfo[MAX_OPEN];

OpenRelTable::OpenRelTable() {

  // initialize relCache and attrCache with nullptr
  // initialise all values in relCache and attrCache to be nullptr and all entries
  // in tableMetaInfo to be free
  for (int i = 0; i < MAX_OPEN; ++i) {
    RelCacheTable::relCache[i] = nullptr;
    AttrCacheTable::attrCache[i] = nullptr;
    tableMetaInfo[i].free = true;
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
  relCacheEntry.searchIndex.block = -1;
  relCacheEntry.searchIndex.slot = -1;

  // allocate this on the heap because we want it to persist outside this function
  RelCacheTable::relCache[RELCAT_RELID] = (struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));
  *(RelCacheTable::relCache[RELCAT_RELID]) = relCacheEntry;

  /**** setting up Attribute Catalog relation in the Relation Cache Table ****/

  // set up the relation cache entry for the attribute catalog similarly
  // from the record at RELCAT_SLOTNUM_FOR_ATTRCAT
  RecBuffer relCatBlock1(RELCAT_BLOCK);
  Attribute relCatRecord1[RELCAT_NO_ATTRS];
  relCatBlock1.getRecord(relCatRecord1, RELCAT_SLOTNUM_FOR_ATTRCAT);
  struct RelCacheEntry attrRelCacheEntry;
  RelCacheTable::recordToRelCatEntry(relCatRecord1,&attrRelCacheEntry.relCatEntry);
  attrRelCacheEntry.recId.block= RELCAT_BLOCK;
  attrRelCacheEntry.recId.slot= RELCAT_SLOTNUM_FOR_ATTRCAT;


  // set the value at RelCacheTable::relCache[ATTRCAT_RELID]
  RelCacheTable::relCache[ATTRCAT_RELID] = (struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));
  *(RelCacheTable::relCache[ATTRCAT_RELID]) = attrRelCacheEntry;



  /************ Setting up Attribute cache entries ************/
  // (we need to populate attribute cache with entries for the relation catalog
  //  and attribute catalog.)

  /**** setting up Relation Catalog relation in the Attribute Cache Table ****/
  RecBuffer attrCatBlock(ATTRCAT_BLOCK);

  Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
  memset(attrCatRecord, 0, sizeof(attrCatRecord));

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
       attrCatBlock1.getRecord(attrCatRecord1,i);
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
  

  // in the tableMetaInfo array
  //   set free = false for RELCAT_RELID and ATTRCAT_RELID
  //   set relname for RELCAT_RELID and ATTRCAT_RELID
  tableMetaInfo[RELCAT_RELID].free = false;
  strcpy(tableMetaInfo[RELCAT_RELID].relName, RELCAT_RELNAME);
  tableMetaInfo[ATTRCAT_RELID].free = false;
  strcpy(tableMetaInfo[ATTRCAT_RELID].relName, ATTRCAT_RELNAME);
}

OpenRelTable::~OpenRelTable() {
  // close all open relations (from rel-id = 2 onwards. Why?)
  for (int i = 2; i < MAX_OPEN; ++i) {
    if (!tableMetaInfo[i].free) {
      OpenRelTable::closeRel(i); // we will implement this function later
    }
  }

 /**** Closing the catalog relations in the relation cache ****/

    //releasing the relation cache entry of the attribute catalog

    if (RelCacheTable::relCache[ATTRCAT_RELID]->dirty/* RelCatEntry of the ATTRCAT_RELID-th RelCacheEntry has been modified */) {

        /* Get the Relation Catalog entry from RelCacheTable::relCache
        Then convert it to a record using RelCacheTable::relCatEntryToRecord(). */
        RecId recId = RelCacheTable::relCache[ATTRCAT_RELID]->recId;
        RelCatEntry attrRelCatEntry = RelCacheTable::relCache[ATTRCAT_RELID]->relCatEntry;
        union Attribute record[RELCAT_NO_ATTRS];
        RelCacheTable::relCatEntryToRecord(&attrRelCatEntry, record);


        // declaring an object of RecBuffer class to write back to the buffer
        RecBuffer relCatBlock(recId.block);

        // Write back to the buffer using relCatBlock.setRecord() with recId.slot
        relCatBlock.setRecord(record, recId.slot);
    }
    // free the memory dynamically allocated to this RelCacheEntry
    free(RelCacheTable::relCache[ATTRCAT_RELID]);
    RelCacheTable::relCache[ATTRCAT_RELID] = nullptr;


    //releasing the relation cache entry of the relation catalog

    if(RelCacheTable::relCache[RELCAT_RELID]->dirty/* RelCatEntry of the RELCAT_RELID-th RelCacheEntry has been modified */) {

        /* Get the Relation Catalog entry from RelCacheTable::relCache
        Then convert it to a record using RelCacheTable::relCatEntryToRecord(). */
        RecId recId = RelCacheTable::relCache[RELCAT_RELID]->recId;
        RelCatEntry relCatEntry = RelCacheTable::relCache[RELCAT_RELID]->relCatEntry;
        union Attribute record[RELCAT_NO_ATTRS];
        RelCacheTable::relCatEntryToRecord(&relCatEntry, record);


        // declaring an object of RecBuffer class to write back to the buffer
        RecBuffer relCatBlock(recId.block);

        // Write back to the buffer using relCatBlock.setRecord() with recId.slot
        relCatBlock.setRecord(record, recId.slot);
    }
    // free the memory dynamically allocated for this RelCacheEntry
    free(RelCacheTable::relCache[RELCAT_RELID]);
    RelCacheTable::relCache[RELCAT_RELID] = nullptr;


    // free the memory allocated for the attribute cache entries of the
    // relation catalog and the attribute catalog
    AttrCacheEntry* curr;
    // free attribute cache entries of relation catalog
    curr = AttrCacheTable::attrCache[RELCAT_RELID];
    while (curr != nullptr) { 
        AttrCacheEntry* temp = curr;
        curr = curr->next;
        free(temp);
                            }
    AttrCacheTable::attrCache[RELCAT_RELID] = nullptr;
    // free attribute cache entries of attribute catalog
    curr = AttrCacheTable::attrCache[ATTRCAT_RELID];
    while (curr != nullptr) {
        AttrCacheEntry* temp = curr;
        curr = curr->next;
        free(temp);
                            }
    AttrCacheTable::attrCache[ATTRCAT_RELID] = nullptr;
}


/* This function will open a relation having name `relName`.
Since we are currently only working with the relation and attribute catalog, we
will just hardcode it. In subsequent stages, we will loop through all the relations
and open the appropriate one.
*/
int OpenRelTable::getRelId(char relName[ATTR_SIZE]) {
 /* traverse through the tableMetaInfo array,
    find the entry in the Open Relation Table corresponding to relName.*/

  // if found return the relation id, else indicate that the relation do not
  // have an entry in the Open Relation Table.
  for (int i = 0; i < MAX_OPEN; ++i) {
    if (!tableMetaInfo[i].free && strcmp(tableMetaInfo[i].relName, relName) == 0) {
      return i;
                                                                                  }
                                      }

  return E_RELNOTOPEN;
}
int OpenRelTable::getFreeOpenRelTableEntry() {

  /* traverse through the tableMetaInfo array,
    find a free entry in the Open Relation Table.*/

  // if found return the relation id, else return E_CACHEFULL.
  for (int i = 0; i < MAX_OPEN; ++i) {
    if (tableMetaInfo[i].free) {
      return i;
                                }
                                      }
  return E_CACHEFULL;
}

int OpenRelTable::openRel( char relName[ATTR_SIZE]) {

  if(/* the relation `relName` already has an entry in the Open Relation Table */
     OpenRelTable::getRelId((char*)relName) >= 0&& OpenRelTable::getRelId((char*)relName)<MAX_OPEN) {
    // (checked using OpenRelTable::getRelId())
    return OpenRelTable::getRelId((char*)relName);

    // return that relation id;
                                                                                                    }
    

  /* find a free slot in the Open Relation Table
     using OpenRelTable::getFreeOpenRelTableEntry(). */
     int freeSlot=OpenRelTable::getFreeOpenRelTableEntry();

  if (freeSlot<0||freeSlot>=MAX_OPEN||freeSlot==E_CACHEFULL/* free slot not available */){
    return E_CACHEFULL;
                                                                                        }
  

  // let relId be used to store the free slot.
  int relId;
  relId=freeSlot;

  /****** Setting up Relation Cache entry for the relation ******/

  /* search for the entry with relation name, relName, in the Relation Catalog using
      BlockAccess::linearSearch().
      Care should be taken to reset the searchIndex of the relation RELCAT_RELID
      before calling linearSearch().*/
      RelCacheTable::resetSearchIndex(RELCAT_RELID);
 
      union Attribute relNameAttr;
      strcpy(relNameAttr.sVal,(char*)relName);

      RecId ret=BlockAccess::linearSearch(RELCAT_RELID,(char*)"RelName",relNameAttr,EQ);


  // relcatRecId stores the rec-id of the relation `relName` in the Relation Catalog.
  RecId relcatRecId;
  relcatRecId=ret;

  if (/* relcatRecId == {-1, -1} */
     relcatRecId.block == -1 && relcatRecId.slot == -1) {
    // (the relation is not found in the Relation Catalog.)
    return E_RELNOTEXIST;
                                                          }


  /* read the record entry corresponding to relcatRecId and create a relCacheEntry
      on it using RecBuffer::getRecord() and RelCacheTable::recordToRelCatEntry().
      update the recId field of this Relation Cache entry to relcatRecId.
      use the Relation Cache entry to set the relId-th entry of the RelCacheTable.
    NOTE: make sure to allocate memory for the RelCacheEntry using malloc()
  */
  RecBuffer relCatBlock(RELCAT_BLOCK);
  Attribute relCatRecord[RELCAT_NO_ATTRS];
  relCatBlock.getRecord(relCatRecord,relcatRecId.slot);
  struct RelCacheEntry relCacheEntry;
  RelCacheTable::recordToRelCatEntry(relCatRecord,&relCacheEntry.relCatEntry);
  relCacheEntry.recId=relcatRecId;

  RelCacheTable::relCache[relId]=(struct RelCacheEntry*)malloc(sizeof(RelCacheEntry));

  *(RelCacheTable::relCache[relId])=relCacheEntry;

  /****** Setting up Attribute Cache entry for the relation ******/

  // let listHead be used to hold the head of the linked list of attrCache entries.
  AttrCacheEntry* listHead;

  /*iterate over all the entries in the Attribute Catalog corresponding to each
  attribute of the relation relName by multiple calls of BlockAccess::linearSearch()
  care should be taken to reset the searchIndex of the relation, ATTRCAT_RELID,
  corresponding to Attribute Catalog before the first call to linearSearch().*/
  RelCacheTable::resetSearchIndex(ATTRCAT_RELID);
  listHead = nullptr;
  AttrCacheEntry* tail = nullptr;
  union Attribute relNameAttr1;
  strcpy(relNameAttr1.sVal, (char*)relName);

  while (true) {
    RecId ret = BlockAccess::linearSearch(ATTRCAT_RELID, (char*)"RelName", relNameAttr1, EQ);
    if (ret.block == -1 && ret.slot == -1) {
      break;
                                            } 
  else    
  {
      /* let attrcatRecId store a valid record id an entry of the relation, relName,
      in the Attribute Catalog.*/
      RecId attrcatRecId;
      attrcatRecId = ret;

      /* read the record entry corresponding to attrcatRecId and create an
      Attribute Cache entry on it using RecBuffer::getRecord() and
      AttrCacheTable::recordToAttrCatEntry().
      update the recId field of this Attribute Cache entry to attrcatRecId.
      add the Attribute Cache entry to the linked list of listHead .*/
      // NOTE: make sure to allocate memory for the AttrCacheEntry using malloc()
      RecBuffer attrCatBlock(attrcatRecId.block);
      Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
      attrCatBlock.getRecord(attrCatRecord, attrcatRecId.slot);
      AttrCacheEntry* attrCacheEntry = (AttrCacheEntry*)malloc(sizeof(AttrCacheEntry));
  
      AttrCacheTable::recordToAttrCatEntry(attrCatRecord, &attrCacheEntry->attrCatEntry);
  
      attrCacheEntry->recId = attrcatRecId;
      attrCacheEntry->next = nullptr;
      if (listHead == nullptr) {
        listHead = attrCacheEntry;
        tail = attrCacheEntry;
      } else {
        tail->next = attrCacheEntry;
        tail = attrCacheEntry;  
  }
  }
}
  // set the relIdth entry of the AttrCacheTable to listHead.

  /****** Setting up metadata in the Open Relation Table for the relation******/

  // update the relIdth entry of the tableMetaInfo with free as false and
  // relName as the input.
  AttrCacheTable::attrCache[relId] = listHead;
  tableMetaInfo[relId].free = false;
  strcpy(tableMetaInfo[relId].relName, (char*)relName);

  
  return relId;
}


int OpenRelTable::closeRel(int relId) {

  if (relId == RELCAT_RELID || relId == ATTRCAT_RELID /* relation is relation catalog or attribute catalog */) {
    return E_NOTPERMITTED;
  }

  if (relId < 0 || relId >= MAX_OPEN  /* invalid relId */) {
    return E_OUTOFBOUND;
                                                            }

  if (tableMetaInfo[relId].free /* relation is not open */) {
    return E_RELNOTOPEN;
                                                            }

  /****** Releasing the Relation Cache entry of the relation ***** */

  if (RelCacheTable::relCache[relId]->dirty/* RelCatEntry of the relId-th Relation Cache entry has been modified */)
  {

    /* Get the Relation Catalog entry from RelCacheTable::relCache
    Then convert it to a record using RelCacheTable::relCatEntryToRecord(). */
    struct RelCatEntry relCatEntry = RelCacheTable::relCache[relId]->relCatEntry;
    union Attribute record[RELCAT_NO_ATTRS];
    RelCacheTable::relCatEntryToRecord(&relCatEntry, record);
    RecId recId = RelCacheTable::relCache[relId]->recId;

    // declaring an object of RecBuffer class to write back to the buffer
    RecBuffer relCatBlock(recId.block);

    // Write back to the buffer using relCatBlock.setRecord() with recId.slot
    relCatBlock.setRecord(record, recId.slot);
    }                                                          
  

  

  


  /****** Set the Open Relation Table entry of the relation as free ******/

  // update `metainfo` to set `relId` as a free slot
  // free the memory allocated in the relation and attribute caches which was
  // allocated in the OpenRelTable::openRel() function
  

  /****** Releasing the Attribute Cache entry of the relation ******/

    // for all the entries in the linked list of the relIdth Attribute Cache entry.
      AttrCacheEntry* curr = AttrCacheTable::attrCache[relId];
    while (curr != nullptr)
    {
        if(curr->dirty/* AttrCatEntry of the current Attribute Cache entry has been modified */)
        {
            /* Get the Attribute Catalog entry from attrCache
             Then convert it to a record using AttrCacheTable::attrCatEntryToRecord().
             Write back that entry by instantiating RecBuffer class. Use recId
             member field and recBuffer.setRecord() */
            struct AttrCatEntry attrCatEntry = curr->attrCatEntry;
            union Attribute record[ATTRCAT_NO_ATTRS];
            AttrCacheTable::attrCatEntryToRecord(&attrCatEntry, record);
            RecBuffer attrCatBlock(curr->recId.block);
            attrCatBlock.setRecord(record, curr->recId.slot);
        }

        // free the memory dynamically alloted to this entry in Attribute
        // Cache linked list and assign nullptr to that entry
        AttrCacheEntry* temp = curr;
        curr = curr->next;
        free(temp);
    }                

  // update `tableMetaInfo` to set `relId` as a free slot
  // update `relCache` and `attrCache` to set the entry at `relId` to nullptr
  free(RelCacheTable::relCache[relId]);
  tableMetaInfo[relId].free = true;
  strcpy(tableMetaInfo[relId].relName, "");
  RelCacheTable::relCache[relId] = nullptr;
  AttrCacheTable::attrCache[relId] = nullptr;

  
  return SUCCESS;
                                      }

                                      