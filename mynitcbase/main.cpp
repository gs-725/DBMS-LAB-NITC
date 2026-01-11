#include "Buffer/StaticBuffer.h"
#include "Cache/OpenRelTable.h"
#include "Disk_Class/Disk.h"
#include "FrontendInterface/FrontendInterface.h"
#include<cstring>
#include<iostream>

int main(int argc, char *argv[]) {
	Disk disk_run;
	StaticBuffer buffer;
	OpenRelTable cache;
  
	for(int i=0;i<2;i++){
		RelCatEntry relCatBuf;
		RelCacheTable::getRelCatEntry(i,&relCatBuf);
		printf("Relation: %s\n", relCatBuf.relName);
		for(int j=0;j<relCatBuf.numAttrs;j++){
			AttrCatEntry attrCatBuf;
			AttrCacheTable::getAttrCatEntry(i,j,&attrCatBuf);
			 printf("  %s: %s\n",attrCatBuf.attrName , (attrCatBuf.attrType == NUMBER) ? "NUM" : "STR");
							}
			    }
  

  return 0;
}
