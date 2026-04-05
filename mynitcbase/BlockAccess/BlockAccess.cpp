#include "BlockAccess.h"

#include <cstring>
#include <iostream>
using namespace std;
RecId BlockAccess::linearSearch(int relId, char attrName[ATTR_SIZE], union Attribute attrVal, int op) {
    // get the previous search index of the relation relId from the relation cache
    // (use RelCacheTable::getSearchIndex() function)
     RecId prevRecId;
    RelCacheTable::getSearchIndex(relId, &prevRecId);
    // let block and slot denote the record id of the record being currently checked
    int block,slot;


    // if the current search index record is invalid(i.e. both block and slot = -1)
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        // (no hits from previous search; search should start from the
        // first record itself)

        // get the first record block of the relation from the relation cache
        // (use RelCacheTable::getRelCatEntry() function of Cache Layer)
        RelCatEntry relCatEntry;
        RelCacheTable::getRelCatEntry(relId, &relCatEntry);

        // block = first record block of the relation
        block = relCatEntry.firstBlk;
        // slot = 0
        slot = 0;   
    }
    else
    {
        // (there is a hit from previous search; search should start from
        // the record next to the search index record)

        // block = search index's block
        block = prevRecId.block;
        // slot = search index's slot + 1
        slot = prevRecId.slot + 1;
    }

    /* The following code searches for the next record in the relation
       that satisfies the given condition
       We start from the record id (block, slot) and iterate over the remaining
       records of the relation
    */
    while (block != -1)
    {
        /* create a RecBuffer object for block (use RecBuffer Constructor for
           existing block) */
        RecBuffer recBuffer(block);

        // get header of the block using RecBuffer::getHeader() function
        struct HeadInfo head;
        recBuffer.getHeader(&head);

        // If slot >= the number of slots per block(i.e. no more slots in this block)
        if (slot >= head.numSlots)
        {
            // update block = right block of block
            block = head.rblock;
            // update slot = 0
            slot = 0;
            continue;  // continue to the beginning of this while loop
        }

        // get slot map of the block using RecBuffer::getSlotMap() function
        unsigned char slotMap[head.numSlots];
        recBuffer.getSlotMap(slotMap);

        // if slot is free skip the loop
        // (i.e. check if slot'th entry in slot map of block contains SLOT_UNOCCUPIED)
        if (slotMap[slot] == SLOT_UNOCCUPIED)
        {
            // increment slot and continue to the next record slot
            slot++;
            continue;
        }

        // get the record with id (block, slot) using RecBuffer::getRecord()
        union Attribute record[head.numAttrs];
        recBuffer.getRecord(record, slot);

        // compare record's attribute value to the the given attrVal as below:
        /*
            firstly get the attribute offset for the attrName attribute
            from the attribute cache entry of the relation using
            AttrCacheTable::getAttrCatEntry()
        */
        /* use the attribute offset to get the value of the attribute from
           current record */
        AttrCatEntry attrCatEntry;
        int attrRet = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry);
        if(attrRet != SUCCESS) {
            return RecId{-1, -1};
        }
        union Attribute recordAttrVal = record[attrCatEntry.offset];

        int cmpVal;  // will store the difference between the attributes
        // set cmpVal using compareAttrs()
        cmpVal = compareAttrs(recordAttrVal, attrVal, attrCatEntry.attrType);

        /* Next task is to check whether this record satisfies the given condition.
           It is determined based on the output of previous comparison and
           the op value received.
           The following code sets the cond variable if the condition is satisfied.
        */
        if (
            (op == NE && cmpVal != 0) ||    // if op is "not equal to"
            (op == LT && cmpVal < 0) ||     // if op is "less than"
            (op == LE && cmpVal <= 0) ||    // if op is "less than or equal to"
            (op == EQ && cmpVal == 0) ||    // if op is "equal to"
            (op == GT && cmpVal > 0) ||     // if op is "greater than"
            (op == GE && cmpVal >= 0)       // if op is "greater than or equal to"
        ) {
            /*
            set the search index in the relation cache as
            the record id of the record that satisfies the given condition
            (use RelCacheTable::setSearchIndex function)
            */
            RecId newRecId = {block, slot};
            RelCacheTable::setSearchIndex(relId, &newRecId);

            return RecId{block, slot};
        }

        slot++;
    }

    // no record in the relation with Id relid satisfies the given condition
    return RecId{-1, -1};
}

int BlockAccess::renameRelation(char oldName[ATTR_SIZE], char newName[ATTR_SIZE]){
    /* reset the searchIndex of the relation catalog using
       RelCacheTable::resetSearchIndex() */
       RelCacheTable::resetSearchIndex(RELCAT_RELID); 

    Attribute newRelationName;    // set newRelationName with newName
    std::strncpy(newRelationName.sVal, newName, ATTR_SIZE);

    // search the relation catalog for an entry with "RelName" = newRelationName
    RecId searchResult = linearSearch(RELCAT_RELID, (char*)"RelName", newRelationName, EQ);

    // If relation with name newName already exists (result of linearSearch
    //                                               is not {-1, -1})
    //    return E_RELEXIST;
    if (searchResult.block != -1 && searchResult.slot != -1) {
        return E_RELEXIST;
                                                            }


    /* reset the searchIndex of the relation catalog using
       RelCacheTable::resetSearchIndex() */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute oldRelationName;    // set oldRelationName with oldName
    std::strncpy(oldRelationName.sVal, oldName, ATTR_SIZE);

    // search the relation catalog for an entry with "RelName" = oldRelationName
    searchResult = linearSearch(RELCAT_RELID, (char*)"RelName", oldRelationName, EQ);
    // If relation with name oldName does not exist (result of linearSearch is {-1, -1})
    //    return E_RELNOTEXIST;
    if (searchResult.block == -1 && searchResult.slot == -1) {
        return E_RELNOTEXIST;
                                                            }

    /* get the relation catalog record of the relation to rename using a RecBuffer
       on the relation catalog [RELCAT_BLOCK] and RecBuffer.getRecord function
    */
    RecBuffer recBuffer(RELCAT_BLOCK);
    union Attribute record[RELCAT_NO_ATTRS];
    recBuffer.getRecord(record, searchResult.slot);
    /* update the relation name attribute in the record with newName.
       (use RELCAT_REL_NAME_INDEX) */
    std::strncpy(record[RELCAT_REL_NAME_INDEX].sVal, newName, ATTR_SIZE);
    // set back the record value using RecBuffer.setRecord
    recBuffer.setRecord(record, searchResult.slot);

    /*
    update all the attribute catalog entries in the attribute catalog corresponding
    to the relation with relation name oldName to the relation name newName
    */

    /* reset the searchIndex of the attribute catalog using
       RelCacheTable::resetSearchIndex() */
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    //for i = 0 to numberOfAttributes :
    //    linearSearch on the attribute catalog for relName = oldRelationName
    //    get the record using RecBuffer.getRecord
    //
    //    update the relName field in the record to newName
    //    set back the record using RecBuffer.setRecord
    while (true) {
        RecId attrSearchResult = linearSearch(ATTRCAT_RELID, (char*)"RelName", oldRelationName, EQ);
        if (attrSearchResult.block == -1 && attrSearchResult.slot == -1) {
            break;
        }

        RecBuffer attrRecBuffer(attrSearchResult.block);
        union Attribute attrRecord[ATTRCAT_NO_ATTRS];
        attrRecBuffer.getRecord(attrRecord, attrSearchResult.slot);

        std::strncpy(attrRecord[ATTRCAT_REL_NAME_INDEX].sVal, newName, ATTR_SIZE);

        attrRecBuffer.setRecord(attrRecord, attrSearchResult.slot);
    }

    return SUCCESS;
}

int BlockAccess::renameAttribute(char relName[ATTR_SIZE], char oldName[ATTR_SIZE], char newName[ATTR_SIZE]) {

    /* reset the searchIndex of the relation catalog using
       RelCacheTable::resetSearchIndex() */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute relNameAttr;    // set relNameAttr to relName
    std::strncpy(relNameAttr.sVal, relName, ATTR_SIZE);

    // Search for the relation with name relName in relation catalog using linearSearch()
    // If relation with name relName does not exist (search returns {-1,-1})
    //    return E_RELNOTEXIST;
    RecId relSearchResult = linearSearch(RELCAT_RELID, (char*)"RelName", relNameAttr, EQ);
    if (relSearchResult.block == -1 && relSearchResult.slot == -1) {
        return E_RELNOTEXIST;
                                                                    }

    /* reset the searchIndex of the attribute catalog using
       RelCacheTable::resetSearchIndex() */
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    /* declare variable attrToRenameRecId used to store the attr-cat recId
    of the attribute to rename */
    RecId attrToRenameRecId{-1, -1};
    Attribute attrCatEntryRecord[ATTRCAT_NO_ATTRS];

    /* iterate over all Attribute Catalog Entry record corresponding to the
       relation to find the required attribute */
    while (true) {
        // linear search on the attribute catalog for RelName = relNameAttr
        RecId attrSearchResult = linearSearch(ATTRCAT_RELID,(char*)"RelName", relNameAttr, EQ);

        // if there are no more attributes left to check (linearSearch returned {-1,-1})
        //     break;
        if (attrSearchResult.block == -1 && attrSearchResult.slot == -1) {
            break;
                                                                            }

        /* Get the record from the attribute catalog using RecBuffer.getRecord
          into attrCatEntryRecord */
        RecBuffer attrRecBuffer(attrSearchResult.block);
        attrRecBuffer.getRecord(attrCatEntryRecord, attrSearchResult.slot);

        // if attrCatEntryRecord.attrName = oldName
        //     attrToRenameRecId = block and slot of this record
        if (std::strncmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, oldName, ATTR_SIZE) == 0) {
            attrToRenameRecId = attrSearchResult;
                                                                                                    }

        // if attrCatEntryRecord.attrName = newName
        //     return E_ATTREXIST;
        if (std::strncmp(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, newName, ATTR_SIZE) == 0) {
            return E_ATTREXIST;
                                                                                                    }
    }

    // if attrToRenameRecId == {-1, -1}
    //     return E_ATTRNOTEXIST;
    if (attrToRenameRecId.block == -1 && attrToRenameRecId.slot == -1) {
        return E_ATTRNOTEXIST;
                                                                        }

    // Update the entry corresponding to the attribute in the Attribute Catalog Relation.
    /*   declare a RecBuffer for attrToRenameRecId.block and get the record at
         attrToRenameRecId.slot */
    //   update the AttrName of the record with newName
    //   set back the record with RecBuffer.setRecord
    RecBuffer attrRecBuffer(attrToRenameRecId.block);
    attrRecBuffer.getRecord(attrCatEntryRecord, attrToRenameRecId.slot);
    std::strncpy(attrCatEntryRecord[ATTRCAT_ATTR_NAME_INDEX].sVal, newName, ATTR_SIZE);
    attrRecBuffer.setRecord(attrCatEntryRecord, attrToRenameRecId.slot);

    return SUCCESS;
}

int BlockAccess::insert(int relId, Attribute *record) {
    // get the relation catalog entry from relation cache
    // ( use RelCacheTable::getRelCatEntry() of Cache Layer)
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(relId, &relCatEntry);

    int blockNum = relCatEntry.firstBlk/* first record block of the relation (from the rel-cat entry)*/;

    // rec_id will be used to store where the new record will be inserted
    RecId rec_id = {-1, -1};

    int numOfSlots = relCatEntry.numSlotsPerBlk/* number of slots per record block */;
    int numOfAttributes = relCatEntry.numAttrs/* number of attributes of the relation */;

    int prevBlockNum =-1 /* block number of the last element in the linked list = -1 */;

    /*
        Traversing the linked list of existing record blocks of the relation
        until a free slot is found OR
        until the end of the list is reached
    */
    while (blockNum != -1) {
        // create a RecBuffer object for blockNum (using appropriate constructor!)
        RecBuffer recBuffer(blockNum);

        // get header of block(blockNum) using RecBuffer::getHeader() function
        struct HeadInfo header;
        int headerRet = recBuffer.getHeader(&header);
        if (headerRet != SUCCESS) {
            return headerRet;
        }

        // get slot map of block(blockNum) using RecBuffer::getSlotMap() function
        unsigned char slotMap[header.numSlots];
        int slotMapRet = recBuffer.getSlotMap(slotMap);
        if (slotMapRet != SUCCESS) {
            return slotMapRet;
        }

        // search for free slot in the block 'blockNum' and store it's rec-id in rec_id
        // (Free slot can be found by iterating over the slot map of the block)
        /* slot map stores SLOT_UNOCCUPIED if slot is free and
           SLOT_OCCUPIED if slot is occupied) */
        

        /* if a free slot is found, set rec_id and discontinue the traversal
           of the linked list of record blocks (break from the loop) */
        for (int slotNum = 0; slotNum < numOfSlots; slotNum++) {
            // if slotNum'th entry in slot map is SLOT_UNOCCUPIED
            if (slotMap[slotNum] == SLOT_UNOCCUPIED) {
                // set rec_id.block = blockNum
                rec_id.block = blockNum;
                // set rec_id.slot = slotNum
                rec_id.slot = slotNum;
                // break from the loop
                break;
                                                    
                                                        }
                                                                }   

        /* otherwise, continue to check the next block by updating the
           block numbers as follows:
              update prevBlockNum = blockNum
              update blockNum = header.rblock (next element in the linked
                                               list of record blocks)
        */
        if (rec_id.block != -1 && rec_id.slot != -1) {
            break;
        } else {
            prevBlockNum = blockNum;
            blockNum = header.rblock;
                }
                            }

    //  if no free slot is found in existing record blocks (rec_id = {-1, -1})
    if (rec_id.block == -1 && rec_id .slot == -1)
    {
        // if relation is RELCAT, do not allocate any more blocks
        //     return E_MAXRELATIONS;
        if (relId == RELCAT_RELID) {
            return E_MAXRELATIONS;
                                    }

        // Otherwise,
        // get a new record block (using the appropriate RecBuffer constructor!)
        RecBuffer newRecBuffer;
        // get the block number of the newly allocated block
        // (use BlockBuffer::getBlockNum() function)
        // let ret be the return value of getBlockNum() function call
        int ret = newRecBuffer.getBlockNum();
   
        if (ret == E_DISKFULL) {
            return E_DISKFULL;
                                }

        // Assign rec_id.block = new block number(i.e. ret) and rec_id.slot = 0
        rec_id.block = ret;
        rec_id .slot = 0;

        /*
            set the header of the new record block such that it links with
            existing record blocks of the relation
            set the block's header as follows:
            blockType: REC, pblock: -1
            lblock
                  = -1 (if linked list of existing record blocks was empty
                         i.e this is the first insertion into the relation)
                  = prevBlockNum (otherwise),
            rblock: -1, numEntries: 0,
            numSlots: numOfSlots, numAttrs: numOfAttributes
            (use BlockBuffer::setHeader() function)
        */
        struct HeadInfo newBlockHeader;
        newBlockHeader.blockType = REC;
        newBlockHeader.pblock = -1;
        if (prevBlockNum == -1) {
            newBlockHeader.lblock = -1;
        } else {
            newBlockHeader.lblock = prevBlockNum;
        }
        newBlockHeader.rblock = -1;
        newBlockHeader.numEntries = 0;
        newBlockHeader.numSlots = numOfSlots;
        newBlockHeader.numAttrs = numOfAttributes;

        /*
            set block's slot map with all slots marked as free
            (i.e. store SLOT_UNOCCUPIED for all the entries)
            (use RecBuffer::setSlotMap() function)
        */
        unsigned char newSlotMap[numOfSlots];
        for (int i = 0; i < numOfSlots; i++) {
            newSlotMap[i] = SLOT_UNOCCUPIED;
                                        }
        
        int setHeaderRet = newRecBuffer.setHeader(&newBlockHeader);
        if (setHeaderRet != SUCCESS) {
            return setHeaderRet;
        }
        int setSlotMapRet = newRecBuffer.setSlotMap(newSlotMap);
        if (setSlotMapRet != SUCCESS) {
            return setSlotMapRet;
        }

        // if prevBlockNum != -1
        if (prevBlockNum != -1)
        {
            // create a RecBuffer object for prevBlockNum
            RecBuffer prevRecBuffer(prevBlockNum);
            // get the header of the block prevBlockNum and
            // update the rblock field of the header to the new block
            // number i.e. rec_id.block
            // (use BlockBuffer::setHeader() function)
            struct HeadInfo prevHeader;
            int prevHeaderRet = prevRecBuffer.getHeader(&prevHeader);
            if (prevHeaderRet != SUCCESS) {
                return prevHeaderRet;
            }
            prevHeader.rblock = rec_id.block;
            int prevSetHeaderRet = prevRecBuffer.setHeader(&prevHeader);
            if (prevSetHeaderRet != SUCCESS) {
                return prevSetHeaderRet;
            }
        }
        // else
        else
        {
            // update first block field in the relation catalog entry to the
            // new block (using RelCacheTable::setRelCatEntry() function)
            relCatEntry.firstBlk = rec_id.block;
            RelCacheTable::setRelCatEntry(relId, &relCatEntry);
        }

        // update last block field in the relation catalog entry to the
        // new block (using RelCacheTable::setRelCatEntry() function)
        relCatEntry.lastBlk = rec_id.block;
        RelCacheTable::setRelCatEntry(relId, &relCatEntry);
    }

    // create a RecBuffer object for rec_id.block
    RecBuffer recBuffer(rec_id.block);
    // insert the record into rec_id'th slot using RecBuffer.setRecord())
    int setRecordRet = recBuffer.setRecord(record, rec_id.slot);
    if (setRecordRet != SUCCESS) {
        return setRecordRet;
    }

    /* update the slot map of the block by marking entry of the slot to
       which record was inserted as occupied) */
    unsigned char slotMap[numOfSlots];
    // (ie store SLOT_OCCUPIED in free_slot'th entry of slot map)
    // (use RecBuffer::getSlotMap() and RecBuffer::setSlotMap() functions)
    int getSlotMapRet = recBuffer.getSlotMap(slotMap);
    if (getSlotMapRet != SUCCESS) {
        return getSlotMapRet;
    }
    slotMap[rec_id .slot] = SLOT_OCCUPIED;
    int setSlotMapRet2 = recBuffer.setSlotMap(slotMap);
    if (setSlotMapRet2 != SUCCESS) {
        return setSlotMapRet2;
    }

    // increment the numEntries field in the header of the block to
    // which record was inserted
    // (use BlockBuffer::getHeader() and BlockBuffer::setHeader() functions)
    struct HeadInfo header;
    int getHeaderRet2 = recBuffer.getHeader(&header);
    if (getHeaderRet2 != SUCCESS) {
        return getHeaderRet2;
    }
    header.numEntries += 1;
    int setHeaderRet2 = recBuffer.setHeader(&header);
    if (setHeaderRet2 != SUCCESS) {
        return setHeaderRet2;
    }

    // Increment the number of records field in the relation cache entry for
    // the relation. (use RelCacheTable::setRelCatEntry function)
    relCatEntry.numRecs += 1;
    RelCacheTable::setRelCatEntry(relId, &relCatEntry);

   /* B+ Tree Insertions */
    // (the following section is only relevant once indexing has been implemented)

    int flag = SUCCESS;
    // Iterate over all the attributes of the relation
    // (let attrOffset be iterator ranging from 0 to numOfAttributes-1)
    for (int attrOffset = 0; attrOffset < numOfAttributes; attrOffset++)
    {
        // get the attribute catalog entry for the attribute from the attribute cache
        // (use AttrCacheTable::getAttrCatEntry() with args relId and attrOffset)
        AttrCatEntry attrCatEntry;
        int attrCatRet = AttrCacheTable::getAttrCatEntry(relId, attrOffset, &attrCatEntry);
        if (attrCatRet != SUCCESS) {
            return attrCatRet;
        }

        // get the root block field from the attribute catalog entry
        int rootBlock = attrCatEntry.rootBlock;

        // if index exists for the attribute(i.e. rootBlock != -1)
            if (rootBlock != -1)
        {
            /* insert the new record into the attribute's bplus tree using
             BPlusTree::bPlusInsert()*/
            int retVal = BPlusTree::bPlusInsert(relId, attrCatEntry.attrName,
                                                record[attrOffset], rec_id);

            if (retVal == E_DISKFULL) {
                //(index for this attribute has been destroyed)
                // flag = E_INDEX_BLOCKS_RELEASED
                flag = E_INDEX_BLOCKS_RELEASED;
            }
        }
    }

    return flag;
}

/*
NOTE: This function will copy the result of the search to the `record` argument.
      The caller should ensure that space is allocated for `record` array
      based on the number of attributes in the relation.
*/
int BlockAccess::search(int relId, Attribute *record, char attrName[ATTR_SIZE], Attribute attrVal, int op) {
    // Declare a variable called recid to store the searched record
    RecId recId;

    /* get the attribute catalog entry from the attribute cache corresponding
    to the relation with Id=relid and with attribute_name=attrName  */
        AttrCatEntry attrCatEntry;
    int attrCatRet = AttrCacheTable::getAttrCatEntry(relId, attrName, &attrCatEntry);

    // if this call returns an error, return the appropriate error code
    if (attrCatRet != SUCCESS) {
        return attrCatRet;
                                }

    // get rootBlock from the attribute catalog entry
    int rootBlock = attrCatEntry.rootBlock;
    /* if Index does not exist for the attribute (check rootBlock == -1) */ 
    if (rootBlock == -1) {

        /* search for the record id (recid) corresponding to the attribute with
           attribute name attrName, with value attrval and satisfying the
           condition op using linearSearch()
        */
        recId = linearSearch(relId, attrName, attrVal, op);

    }

    /* else */ 
    else {
        // (index exists for the attribute)

        /* search for the record id (recid) correspoding to the attribute with
        attribute name attrName and with value attrval and satisfying the
        condition op using BPlusTree::bPlusSearch() */
        recId = BPlusTree::bPlusSearch(relId, attrName, attrVal, op);
    }


    // if there's no record satisfying the given condition (recId = {-1, -1})
    //     return E_NOTFOUND;
    if (recId.block == -1 && recId.slot == -1) {
        return E_NOTFOUND;
                                                            }

    /* Copy the record with record id (recId) to the record buffer (record).
       For this, instantiate a RecBuffer class object by passing the recId and
       call the appropriate method to fetch the record
    */
    RecBuffer recBuffer(recId.block);
    recBuffer.getRecord(record, recId.slot);


    return SUCCESS;
}

int BlockAccess::deleteRelation(char relName[ATTR_SIZE]) {
    // if the relation to delete is either Relation Catalog or Attribute Catalog,
    //     return E_NOTPERMITTED
        // (check if the relation names are either "RELATIONCAT" and "ATTRIBUTECAT".
        // you may use the following constants: RELCAT_NAME and ATTRCAT_NAME)
    if (std::strncmp(relName, RELCAT_RELNAME, ATTR_SIZE) == 0 ||
        std::strncmp(relName, ATTRCAT_RELNAME, ATTR_SIZE) == 0) {
        return E_NOTPERMITTED;
                                                                }

    /* reset the searchIndex of the relation catalog using
       RelCacheTable::resetSearchIndex() */
    RelCacheTable::resetSearchIndex(RELCAT_RELID);

    Attribute relNameAttr; // (stores relName as type union Attribute)
    // assign relNameAttr.sVal = relName
    std::strncpy(relNameAttr.sVal, relName, ATTR_SIZE);

    //  linearSearch on the relation catalog for RelName = relNameAttr
    RecId relSearchResult = linearSearch(RELCAT_RELID, (char*)"RelName", relNameAttr, EQ);

    // if the relation does not exist (linearSearch returned {-1, -1})
    //     return E_RELNOTEXIST
    if (relSearchResult.block == -1 && relSearchResult.slot == -1) {
        return E_RELNOTEXIST;
                                                                    }

    Attribute relCatEntryRecord[RELCAT_NO_ATTRS];
    /* store the relation catalog record corresponding to the relation in
       relCatEntryRecord using RecBuffer.getRecord */
    RecBuffer relCatRecBuffer(RELCAT_BLOCK);
    relCatRecBuffer.getRecord(relCatEntryRecord, relSearchResult .slot);

    /* get the first record block of the relation (firstBlock) using the
       relation catalog entry record */
    int firstBlock =relCatEntryRecord[RELCAT_FIRST_BLOCK_INDEX].nVal;
    /* get the number of attributes corresponding to the relation (numAttrs)
       using the relation catalog entry record */
    int numAttrs = relCatEntryRecord[RELCAT_NO_ATTRIBUTES_INDEX].nVal;

    /*
     Delete all the record blocks of the relation
    */
    // for each record block of the relation:
    //     get block header using BlockBuffer.getHeader
    //     get the next block from the header (rblock)
    //     release the block using BlockBuffer.releaseBlock
    //
    //     Hint: to know if we reached the end, check if nextBlock = -1
    int currentBlock = firstBlock;
    while (currentBlock != -1) {
        RecBuffer recBuffer(currentBlock);
        struct HeadInfo header;
        recBuffer.getHeader(&header);
        int nextBlock = header.rblock;
        recBuffer.releaseBlock();
        currentBlock = nextBlock;
                                    }


    /***
        Deleting attribute catalog entries corresponding the relation and index
        blocks corresponding to the relation with relName on its attributes
    ***/

    // reset the searchIndex of the attribute catalog
    RelCacheTable::resetSearchIndex(ATTRCAT_RELID);

    // Get the relation catalog entry for ATTRCAT so we can update it when blocks are released
    RelCatEntry attrCatRelEntry;
    RelCacheTable::getRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry);

    int numberOfAttributesDeleted = 0;

    while(true) {
        RecId attrCatRecId;
        // attrCatRecId = linearSearch on attribute catalog for RelName = relNameAttr
        attrCatRecId = linearSearch(ATTRCAT_RELID, (char*)"RelName", relNameAttr, EQ);

        // if no more attributes to iterate over (attrCatRecId == {-1, -1})
        //     break;
        if (attrCatRecId.block == -1 && attrCatRecId.slot == -1) {
            break;
                                                                }

        numberOfAttributesDeleted++;

        // create a RecBuffer for attrCatRecId.block
        // get the header of the block
        // get the record corresponding to attrCatRecId.slot
        RecBuffer recBuffer(attrCatRecId.block);
        struct HeadInfo header;
        recBuffer.getHeader(&header);
        union Attribute attrCatRecord[ATTRCAT_NO_ATTRS];
        recBuffer.getRecord(attrCatRecord, attrCatRecId.slot);

        // declare variable rootBlock which will be used to store the root
        // block field from the attribute catalog record.
        int rootBlock = attrCatRecord[ATTRCAT_ROOT_BLOCK_INDEX].nVal;
        // (This will be used later to delete any indexes if it exists)

        // Update the Slotmap for the block by setting the slot as SLOT_UNOCCUPIED
        // Hint: use RecBuffer.getSlotMap and RecBuffer.setSlotMap
        unsigned char slotMap[header.numSlots];
        recBuffer.getSlotMap(slotMap);
        slotMap[attrCatRecId.slot] = SLOT_UNOCCUPIED;
        recBuffer.setSlotMap(slotMap);
        /* Decrement the numEntries in the header of the block corresponding to
           the attribute catalog entry and then set back the header
           using RecBuffer.setHeader */
        header.numEntries -= 1;
        recBuffer.setHeader(&header);

        /* If number of entries become 0, releaseBlock is called after fixing
           the linked list.
        */

        if (header.numEntries == 0) {
            /* Standard Linked List Delete for a Block
               Get the header of the left block and set it's rblock to this
               block's rblock
            */
            if (header.lblock!=-1) {
                /* Get the header of the left block and set it's rblock to
                   this block's rblock */ 
                RecBuffer leftBuffer(header.lblock);
                struct HeadInfo leftHeader;
                leftBuffer.getHeader(&leftHeader);
                leftHeader.rblock = header.rblock;
                leftBuffer.setHeader(&leftHeader);
                                    }
            else {
                // (the block being released is the "First Block" of the attribute catalog.)
                /* update the Attribute Catalog's relation catalog entry's FirstBlock field 
                   with the block number of the next block. */
                attrCatRelEntry.firstBlk = header.rblock;
                RelCacheTable::setRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry);

                }

            // create a RecBuffer for rblock and call appropriate methods

            if (header.rblock != -1) {
                /* Get the header of the right block and set it's lblock to
                   this block's lblock */
                RecBuffer rightBuffer(header.rblock);
                struct HeadInfo rightHeader;
                rightBuffer.getHeader(&rightHeader);
                rightHeader.lblock = header.lblock;
                rightBuffer.setHeader(&rightHeader);

            } else {
                // (the block being released is the "Last Block" of the attribute catalog.)
                /* update the Attribute Catalog's relation catalog entry's LastBlock field 
                   with the block number of the previous block. */
                attrCatRelEntry.lastBlk = header.lblock;
                RelCacheTable::setRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry);
            }

            // (Since the attribute catalog will never be empty(why?), we do not
            //  need to handle the case of the linked list becoming empty - i.e
            //  every block of the attribute catalog gets released.)

            // call releaseBlock()
            recBuffer.releaseBlock();
        }

        // (the following part is only relevant once indexing has been implemented)
        // if index exists for the attribute (rootBlock != -1), call bplus destroy
        //if (rootBlock != -1) {
            // delete the bplus tree rooted at rootBlock using BPlusTree::bPlusDestroy()
        //}
        if (rootBlock != -1) {
            // delete the bplus tree rooted at rootBlock using BPlusTree::bPlusDestroy()
            BPlusTree::bPlusDestroy(rootBlock);
        }
    }

    /*** Delete the entry corresponding to the relation from relation catalog ***/
    // Fetch the header of Relcat block
    struct HeadInfo relCatHeader;
    relCatRecBuffer.getHeader(&relCatHeader);

    /* Decrement the numEntries in the header of the block corresponding to the
       relation catalog entry and set it back */
    relCatHeader.numEntries -= 1;
    relCatRecBuffer.setHeader(&relCatHeader);

    /* Get the slotmap in relation catalog, update it by marking the slot as
       free(SLOT_UNOCCUPIED) and set it back. */
    unsigned char relCatSlotMap[relCatHeader.numSlots];
    relCatRecBuffer.getSlotMap(relCatSlotMap);
    relCatSlotMap[relSearchResult.slot] = SLOT_UNOCCUPIED;
    relCatRecBuffer.setSlotMap(relCatSlotMap);

    /*** Updating the Relation Cache Table ***/
    /** Update relation catalog record entry (number of records in relation
        catalog is decreased by 1) **/
    // Get the entry corresponding to relation catalog from the relation
    // cache and update the number of records and set it back
    // (using RelCacheTable::setRelCatEntry() function)
    RelCatEntry relCatEntry;
    RelCacheTable::getRelCatEntry(RELCAT_RELID, &relCatEntry);
    relCatEntry.numRecs -= 1;
    RelCacheTable::setRelCatEntry(RELCAT_RELID, &relCatEntry);

    /** Update attribute catalog entry (number of records in attribute catalog
        is decreased by numberOfAttributesDeleted) **/
    // i.e., #Records = #Records - numberOfAttributesDeleted
    RelCacheTable::getRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry); 

    // Get the entry corresponding to attribute catalog from the relation
    // cache and update the number of records and set it back
    // (using RelCacheTable::setRelCatEntry() function)
    attrCatRelEntry.numRecs -= numberOfAttributesDeleted;
    RelCacheTable::setRelCatEntry(ATTRCAT_RELID, &attrCatRelEntry);

    return SUCCESS;
}


/*
NOTE: the caller is expected to allocate space for the argument `record` based
      on the size of the relation. This function will only copy the result of
      the projection onto the array pointed to by the argument.
*/
int BlockAccess::project(int relId, Attribute *record) {
    // get the previous search index of the relation relId from the relation
    // cache (use RelCacheTable::getSearchIndex() function)
    RecId prevRecId;
    RelCacheTable::getSearchIndex(relId, &prevRecId);

    // declare block and slot which will be used to store the record id of the
    // slot we need to check.
    int block, slot;

    /* if the current search index record is invalid(i.e. = {-1, -1})
       (this only happens when the caller reset the search index)
    */
    if (prevRecId.block == -1 && prevRecId.slot == -1)
    {
        // (new project operation. start from beginning)

        // get the first record block of the relation from the relation cache
        // (use RelCacheTable::getRelCatEntry() function of Cache Layer)
        RelCatEntry relCatEntry;
        RelCacheTable::getRelCatEntry(relId, &relCatEntry);

        // block = first record block of the relation
        // slot = 0
        block = relCatEntry.firstBlk;
        slot = 0;
    }
    else
    {
        // (a project/search operation is already in progress)

        // block = previous search index's block
        // slot = previous search index's slot + 1
        block = prevRecId.block;
        slot = prevRecId.slot + 1;
    }


    // The following code finds the next record of the relation
    /* Start from the record id (block, slot) and iterate over the remaining
       records of the relation */
    while (block != -1)
    {
        // create a RecBuffer object for block (using appropriate constructor!)
        RecBuffer recBuffer(block);

        // get header of the block using RecBuffer::getHeader() function
        // get slot map of the block using RecBuffer::getSlotMap() function
        struct HeadInfo head;
        recBuffer.getHeader(&head);
        unsigned char slotMap[head.numSlots];
        recBuffer.getSlotMap(slotMap);

        if(slot>=head.numSlots/* slot >= the number of slots per block*/)
        {
            // (no more slots in this block)
            // update block = right block of block
            block = head.rblock;
            // update slot = 0
            slot = 0;
            continue;  // continue to the beginning of this while loop
            // (NOTE: if this is the last block, rblock would be -1. this would
            //        set block = -1 and fail the loop condition )
        }
        else if (slotMap[slot]==SLOT_UNOCCUPIED/* slot is free */)
        { // (i.e slot-th entry in slotMap contains SLOT_UNOCCUPIED)

            // increment slot
            slot++;
        }
        else {
            // (the next occupied slot / record has been found)

            break;
        }
    }

    if (block == -1){
        // (a record was not found. all records exhausted)
        return E_NOTFOUND;
    }

    // declare nextRecId to store the RecId of the record found
    RecId nextRecId{block, slot};

    // set the search index to nextRecId using RelCacheTable::setSearchIndex
    RelCacheTable::setSearchIndex(relId, &nextRecId);

    /* Copy the record with record id (nextRecId) to the record buffer (record)
       For this Instantiate a RecBuffer class object by passing the recId and
       call the appropriate method to fetch the record
    */
    RecBuffer recBuffer(nextRecId.block);
    recBuffer.getRecord(record, nextRecId.slot);

    return SUCCESS;
}