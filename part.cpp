/********************************************************************************
***    Copyright (c) 2008-2012 Regents of the Shahid Beheshti University
***
***    Ali Jahanian
***    Contact author: jahanian@sbu.ac.ir
***    Affiliation:   Shahid Beheshti University, VLSI Design Automation Lab.
***    Velenjak, Tehran, IRAN.
***
***    Permission is hereby granted, free of charge, to any person obtaining
***    a copy of this software and associated documentation files, to deal in
***    the Software without restriction, including without limitation
***    the rights to use, copy, modify, merge, publish, distribute, sublicense,
***    and/or sell copies of the Software, and to permit persons to whom the
***    Software is furnished to do so, subject to the following conditions:
***        1. The above copyright notice and this permission notice shall be
***           included in all copies or substantial portions of the Software.
***        2. The software is provided "AS IS", without warranty of any kind,
***           express or implied.
*********************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <part.h>
#include <stdio.h>
#include <math.h>
#include <time.h>


#include <iostream>
#include <list>
#include <vector>
#include <map>



using namespace std;
#include <atlasDB.h>
float BALANCE_RATIO = 0.1; // |Size(A) - Size(B)| <= 0.3 * Size(all)
// -#- //
int bucketSize = 201;
fmNode* bucket[201];
int maxIndex;



//-----------------------------------------------------------
// Constructors
//-----------------------------------------------------------
fmPart::fmPart()
{
	nList = new list <fmNode *>;
	eList = new list <fmEdge *>;
	moves = new list <fmMove *>;
	updatedNodes = new list <fmNode *>;
	
}

//-----------------------------------------------------------
// Destructors
//-----------------------------------------------------------
fmPart::~fmPart()
{
}

int fmPart::doPart ( unsigned partNumber )
{
	// -#- //
	clock_t t;
	t = clock();
	bool endCondition = false;
	fmNode *maxGainNode = NULL;
	fmMove *lastMove;
	unsigned j = 0;
// 	printNetlist();
	initPart ( partNumber );
	printf ( "\tUnbalance ratio = %2.2f\% \n", BALANCE_RATIO*100);
	printf ( "\tInitial Part1.szie = %d, Initial part2.size = %d \n", partSize(0), partSize(1));
	//printParts();
	unsigned initCutsize = cutsize();
	printf ( "\tInitial cutsize = %d\n", initCutsize);
	unlockAll();
	while ( endCondition == false )
	{
		printf ( "\tIteration %d: \n", j );
		//printParts();
		for ( unsigned i = 0; i < nList->size();i ++ )
		{
			//printf ( "\tRound %d: \n", i );
			if ( i == 0 ) // First Move
				maxGainNode = computeGains();
			else
				maxGainNode = updateGains ( lastMove->node );
		
			maxGainNode->partNo = 1 - maxGainNode->partNo;
			maxGainNode->lock = true;

			lastMove = new fmMove;
			lastMove->node = maxGainNode;
			lastMove->gain = maxGainNode->gain;
			moves->push_back ( lastMove );
			if ( i % 100 == 0)
				printf("/%d",i);
		}
		
		printf("/");
		endCondition = analyzeMoves(); // Accept Mamimum Gain Move Sequence
		unlockAll();
		moves->erase ( moves->begin(), moves->end() );
		j ++;
		printf ( "\n\tCutsize = %d \n", cutsize() );
	}
	printParts();
	unsigned finalCutsize = cutsize();
	printf ( "\tPart1.szie = %d, part2.size = %d \n", partSize(0), partSize(1));
	printf ( "\tFinal cutsize = %d\n\n\n", finalCutsize );
	t = clock() - t;
	printf("\nIt took %d clicks and %f seconds to finish doPart().\n", t, ((float) t)/(CLOCKS_PER_SEC));
	return 1;
}

bool fmPart::analyzeMoves()
{
	list <fmMove *>::iterator iter;
	fmMove *aMove;
	int sumOfGains, maxGain = 0, maxGainMoveIndex = -1, i;

	sumOfGains = 0;
	for ( i = 0, iter = moves->begin();iter != moves->end();iter ++, i++ )
	{
		aMove = ( fmMove * ) ( *iter );
		sumOfGains += aMove->gain;
		if ( sumOfGains >= maxGain )
		{
			maxGain = sumOfGains;
			maxGainMoveIndex = i;
		}
	}
	if ( maxGain <= 0 )
		maxGainMoveIndex = -1;

	printf ( " MaxAdditiveGain = %d , Index of maxGainMove = %d", maxGain, maxGainMoveIndex );

	for ( i = 0, iter = moves->begin();iter != moves->end();iter ++, i ++ )
	{
		aMove = ( fmMove * ) ( *iter );
		if ( i > maxGainMoveIndex )
			aMove->node->partNo = 1 - aMove->node->partNo;
	}
	if ( maxGain > 0 )
		return false;
	else
		return true;
}

void fmPart::unlockAll()
{
	list <fmNode *>::iterator iter1;
	fmNode *aNode;

	for ( iter1 = nList->begin(); iter1 != nList->end(); iter1 ++ )
	{
		aNode = ( fmNode * ) ( * iter1 );
		aNode->lock = false;
	}
}
//*****************************
// compute gain of all cells
//*****************************
fmNode *fmPart::computeGains()
{
	list <fmNode *>::iterator iter1, iter3;
	list <fmEdge *>::iterator iter2;
	fmNode *aNode1, *aNode2;
	fmEdge *anEdge;
	bool foundNode, hasFS, hasTE;
	int maxGain = 0x80000000;
	fmNode *maxGainNode = NULL;
	unsigned unbalanceBound, unbalanceDegree;


	

	for (int i=0; i<201; i++)
	{
		bucket[i] = NULL;
	}
	
	unbalanceBound  = (unsigned)(nList->size() * BALANCE_RATIO);
	for ( iter1 = nList->begin(); iter1 != nList->end(); iter1 ++ )
	{
		aNode1 = ( fmNode * ) ( * iter1 );
		aNode1->fs = 0;
		aNode1->te = 0;
		aNode1->gain = 0;
		// -#- //
		aNode1->next = NULL;
		aNode1->prev = NULL;
		aNode1->isHead = false;
		if ( aNode1->lock == true )
			continue;
		for ( iter2 = aNode1->connectedEdges->begin(); iter2 != aNode1->connectedEdges->end(); iter2 ++ )
		{
			anEdge = ( fmEdge * ) ( * iter2 );
			hasFS = true;
			hasTE = true;
			for ( iter3 = anEdge->nodes->begin(); iter3 != anEdge->nodes->end(); iter3 ++ )
			{
				aNode2 = ( fmNode * ) ( * iter3 );
				if ( aNode2 != aNode1 )
				{
					if ( aNode2->partNo == aNode1->partNo )
						hasFS = false;
					if ( aNode2->partNo != aNode1->partNo )
						hasTE = false;
				}
			}
			if ( hasFS == true )
				aNode1->fs ++;
			if ( hasTE == true )
				aNode1->te ++;
		}
		aNode1->gain = aNode1->fs - aNode1->te;
		unbalanceDegree = abs ( ( partSize ( 1 - aNode1->partNo ) + 1 ) - ( partSize ( aNode1->partNo ) - 1 ) );
		if ( ( aNode1->gain >=  maxGain ) && ( unbalanceDegree <=  unbalanceBound ) )
		{
			maxGain = aNode1->gain;
			maxGainNode = aNode1;
	// -#- //
			maxIndex = maxGain + 100;
		}
	// -#- //
		int aNode1Index = aNode1->gain + 100;
		bucket[aNode1Index] = insertNodeIntoLinkedList(bucket[aNode1Index], aNode1);

	}

	// -#- //
// 	printBucket(bucket, bucketSize);
	
	if ( maxGainNode == NULL )
	{
		printf ( "Error: cannot find max gain node.\n" );
		exit ( 1 );
	}

	// -#- //
	removeNodeFromLinkedList(maxGainNode);
	return maxGainNode;
}

//************************************
// Update gain of the selected cells
//************************************

fmNode *fmPart::updateGains ( fmNode *movedNode )
{
	list <fmNode *>::iterator iter1, iter3;
	list <fmEdge *>::iterator iter2;
	fmNode *aNode1, *aNode2;
	fmEdge *anEdge;
	bool foundNode, hasFS, hasTE;
	int maxGain = 0x80000000;
	fmNode *maxGainNode = NULL;
	unsigned unbalanceBound, unbalanceDegree;
	unbalanceBound  = (unsigned)(nList->size() * BALANCE_RATIO);
  updatedNodes->erase(updatedNodes->begin(), updatedNodes->end());
	// Create list of the nodes that should be updated.
	//updatedNodes->push_back ( movedNode );
	for ( iter1 = movedNode->neighborNodes->begin(); iter1 != movedNode->neighborNodes->end(); iter1 ++ )
	{
		aNode1 = ( fmNode * ) ( * iter1 );
		if (aNode1->lock == false)
			updatedNodes->push_back ( aNode1 );
	}
	for ( iter1 = updatedNodes->begin(); iter1 != updatedNodes->end(); iter1 ++ )
	{
		aNode1 = ( fmNode * ) ( * iter1 );
		// -#- //
//		printf("\taNode1 to remove: %d, aNode1 gain: %d\n", aNode1->nodeID, aNode1->gain);
// 		printf("\tPREV = %d, NEXT = %d\n", aNode1->prev->nodeID, aNode1->next->nodeID);
		removeNodeFromLinkedList(aNode1);
		aNode1->gain = aNode1->fs = aNode1->te = 0;
		for ( iter2 = aNode1->connectedEdges->begin(); iter2 != aNode1->connectedEdges->end(); iter2 ++ )
		{
			anEdge = ( fmEdge * ) ( * iter2 );
			hasFS = true;
			hasTE = true;
			for ( iter3 = anEdge->nodes->begin(); iter3 != anEdge->nodes->end(); iter3 ++ )
			{
				aNode2 = ( fmNode * ) ( * iter3 );
				if ( aNode2 != aNode1 )
				{
					if ( aNode2->partNo == aNode1->partNo )
						hasFS = false;
					if ( aNode2->partNo != aNode1->partNo )
						hasTE = false;
				}
			}
			if ( hasFS == true )
				aNode1->fs ++;
			if ( hasTE == true )
				aNode1->te ++;
		}
		aNode1->gain = aNode1->fs - aNode1->te;

		// -#- //
		int aNode1Index = aNode1->gain + 100;
		if (aNode1Index > maxIndex)
			maxIndex = aNode1Index;
		bucket[aNode1Index] = insertNodeIntoLinkedList(bucket[aNode1Index], aNode1);

			// -#- //
// 		printBucket(bucket, bucketSize);
	
	}

	// -#- //
	while (bucket[maxIndex] == NULL and maxIndex >= 0)
	{
		maxIndex = maxIndex - 1;
	}
	aNode1 = bucket[maxIndex];
	bool balanceCondition = false;
	int index = maxIndex;
	fmNode* nextPtr;
	fmNode* prevPtr;
	while(!balanceCondition)
	{
		unbalanceDegree = abs ( ( partSize ( 1 - aNode1->partNo ) + 1 ) - ( partSize ( aNode1->partNo ) - 1 ) );
		if ( unbalanceDegree <=  unbalanceBound ) 
		{
			removeNodeFromLinkedList(aNode1);
			maxGainNode = aNode1;
			balanceCondition = true;
		}
		else
		{
			if(aNode1->next != NULL)
				aNode1 = aNode1->next;
			else
			{
				do
				{
					index = index - 1;
					
				}
				while (bucket[index] == NULL and index >= 0);
				aNode1 = bucket[index];
			}
		}
	}
	return maxGainNode;
}

void fmPart::initPart ( unsigned partNumber )
{
	list <fmNode *>::iterator iter;
	fmNode *aNode;
	unsigned i, partNo, partCapacity;
	unsigned p0size = 0, p1size = 0;

	partCapacity = nList->size() / partNumber;
	partNo = 0;
	for ( i = 0, iter = nList->begin(); iter != nList->end(); iter ++,i ++ )
	{
		aNode = ( fmNode * ) ( * iter );
		aNode->partNo = partNo;
		if ( i == ( partCapacity - 1 ) )
			partNo++;
	}
}

unsigned fmPart::cutsize()
{
	list <fmEdge *>::iterator iter1;
	list <fmNode *>::iterator iter2;
	fmNode *aNode1, *aNode2;
	fmEdge *anEdge;
	unsigned cs = 0;

	for ( iter1 = eList->begin(); iter1 != eList->end(); iter1 ++ )
	{
		anEdge = ( fmEdge * ) ( * iter1 );
		iter2 = anEdge->nodes->begin();
		aNode1 = ( fmNode * ) ( * iter2 );
		iter2 ++;
		for ( ;iter2 != anEdge->nodes->end(); iter2 ++ )
		{
			aNode2 = ( fmNode * ) ( * iter2 );
			if ( aNode1->partNo != aNode2->partNo )
			{
				cs ++;
				break;
			}
		}
	}
	return cs;
}

void fmPart::printNetlist()
{
	list <fmEdge *>::iterator iter1;
	list <fmNode *>::iterator iter2, iter3;
	fmNode *aNode, *aNode2;
	fmEdge *anEdge;

	for ( iter1 = eList->begin(); iter1 != eList->end(); iter1 ++ )
	{
		anEdge = ( fmEdge * ) ( * iter1 );
		printf ( "Net %d <%s>\n", anEdge->edgeID, anEdge->edgeName );
		for ( iter2 = anEdge->nodes->begin(); iter2 != anEdge->nodes->end(); iter2 ++ )
		{
			aNode = ( fmNode * ) ( * iter2 );
			if ( aNode->type == FM_CELL )
				printf ( "\tNode %d <%s>\n", aNode->nodeID, aNode->nodeName );
			else if ( aNode->type == FM_PIN )
				printf ( "\tPIN %d <%s>\n", aNode->nodeID, aNode->nodeName );
		}
	}

	printf ( "\n\nNeighboring Nodes:\n" );
	for ( iter2 = nList->begin(); iter2 != nList->end(); iter2 ++ )
	{
		aNode = ( fmNode * ) ( * iter2 );
		printf ( "\tNode <%s> with %d neighbors:\n\t\t", aNode->nodeName, aNode->neighborNodes->size() );
		for ( iter3 = aNode->neighborNodes->begin(); iter3 != aNode->neighborNodes->end(); iter3 ++ )
		{
			aNode2 = ( fmNode * ) ( * iter3 );
			printf ( "<%s> ", aNode2->nodeName );
		}
		printf ( "\n" );
	}


	printf ( "\n\nConnected Edges:\n" );
	for ( iter2 = nList->begin(); iter2 != nList->end(); iter2 ++ )
	{
		aNode = ( fmNode * ) ( * iter2 );
		printf ( "\tNode <%s> with %d connected edges:\n\t\t", aNode->nodeName, aNode->connectedEdges->size() );
		for ( iter1 = aNode->connectedEdges->begin(); iter1 != aNode->connectedEdges->end(); iter1 ++ )
		{
			anEdge = ( fmEdge * ) ( * iter1 );
			printf ( "<%s> ", anEdge->edgeName );
		}
		printf ( "\n" );
	}
}

void fmPart::printParts()
{
	list <fmNode *>::iterator iter1;
	fmNode *aNode;
	int i;

	printf ( "\n\tPart 0:\n\t\t" );
	for ( i = 1, iter1 = nList->begin(); iter1 != nList->end(); iter1 ++ )
	{
		aNode = ( fmNode * ) ( * iter1 );
		if ( aNode->partNo == 0 )
		{
			printf ( "%s ", aNode->nodeName );
			if ( ( i % 10 ) == 0 )
				printf ( "\n\t\t" );
			i ++;
		}
	}
	printf ( "\n\tPart 1:\n\t\t" );
	for ( i = 1, iter1 = nList->begin(); iter1 != nList->end(); iter1 ++ )
	{
		aNode = ( fmNode * ) ( * iter1 );
		if ( aNode->partNo == 1 )
		{
			printf ( "%s ", aNode->nodeName );
			if ( ( i % 10 ) == 0 )
				printf ( "\n\t\t" );
			i ++;
		}
	}
	printf ( "\n" );
}

unsigned fmPart::partSize ( unsigned partNo )
{
	list <fmNode *>::iterator iter1;
	fmNode *aNode;
	unsigned size = 0;

	for ( iter1 = nList->begin(); iter1 != nList->end(); iter1 ++ )
	{
		aNode = ( fmNode * ) ( * iter1 );
		if ( aNode->partNo == partNo )
			size ++;
	}
	return size;
}

// -#- //
fmNode* fmPart::insertNodeIntoLinkedList(fmNode* head, fmNode* aNode)
{
	if(head == NULL)
	{
		aNode->isHead = true;
		head = aNode;
		
	}
	else
	{
		fmNode* ptr;
		ptr = head;
		ptr->isHead = false;
		ptr->prev = aNode;
		aNode->next = ptr;
		aNode->isHead = true;
		head = aNode;
	}
	return head;
}


	void fmPart::removeNodeFromLinkedList(fmNode* node)
{
	int nodeIndex = node->gain + 100;
	fmNode* prevPtr;
	fmNode* nextPtr;
	prevPtr = node->prev;
	nextPtr = node->next;
	if(prevPtr != NULL)
		prevPtr->next = nextPtr;
	if(nextPtr != NULL)
		nextPtr->prev = prevPtr;
	if(node->isHead)
	{
		bucket[nodeIndex] = nextPtr;
		if(nextPtr != NULL)
			nextPtr->isHead = true;
	}
	node->isHead = false;
	node->next = NULL;
	node->prev = NULL;
}

void fmPart::printLinkedList(fmNode* head)
{
	while (head != NULL)
	{
		cout << head->nodeID << " -> ";
		head = head->next;
	}
	cout << "NULL" << endl;
};

void fmPart::printBucket(fmNode* bucket[], int bucketSize)
{
	
	for (int i = 0; i < bucketSize; i++)
		{
			if (bucket[i] != NULL)
			{
				printf("\t\tNode Index = %d , Node Gain = %d , \n", i, bucket[i]->gain);
				cout << "\t\t\t";
				printLinkedList(bucket[i]);
			}
		}
}
