/*
 * This file automatically produced by /usr/local/Wolfram/Mathematica/13.2/SystemFiles/Links/WSTP/DeveloperKit/Linux-x86-64/CompilerAdditions/wsprep from:
 *	src/link.tm
 * wsprep Revision 19 Copyright (c) Wolfram Research, Inc. 1990-2023
 */

#define WSPREP_REVISION 19

#include "wstp.h"

#if defined(__cplusplus)
#define WSVOIDPARAM
#if __cplusplus >= 201103L
#define WSNULL nullptr
#endif
#endif

#if !defined(WSVOIDPARAM)
#define WSVOIDPARAM void
#endif
#if !defined(WSNULL)
#define WSNULL 0
#endif

int WSAbort = 0;
int WSDone  = 0;
long WSSpecialCharacter = '\0';

WSLINK stdlink = WSNULL;
WSEnvironment stdenv = WSNULL;
WSYieldFunctionObject stdyielder = (WSYieldFunctionObject)WSNULL;
WSMessageHandlerObject stdhandler = (WSMessageHandlerObject)WSNULL;

extern int WSDoCallPacket(WSLINK);
extern int WSEvaluate( WSLINK, char *);
extern int WSEvaluateString( WSLINK, char *);

/********************************* end header *********************************/


void diffeqcache ( const char * tp_1, const char * tp_2);

static int tr_0( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSNewPacket(wslp) ) goto L2;

	diffeqcache(tp_1, tp_2);

	res = 1;
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_0 */


void clearcache ( const char * tp_1);

static int tr_1( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSNewPacket(wslp) ) goto L1;

	clearcache(tp_1);

	res = 1;
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_1 */


void inquirecache ( WSVOIDPARAM);

static int tr_2( WSLINK wslp)
{
	int	res = 0;
	if ( ! WSNewPacket(wslp) ) goto L0;
	if( !wslp) return res; /* avoid unused parameter warning */

	inquirecache();

	res = 1;

L0:	return res;
} /* tr_2 */


void amflow ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_3( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	amflow(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_3 */


void regularexpansion ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4);

static int tr_4( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSNewPacket(wslp) ) goto L4;

	regularexpansion(tp_1, tp_2, tp_3, tp_4);

	res = 1;
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_4 */


void calcrun ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4);

static int tr_5( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSNewPacket(wslp) ) goto L4;

	calcrun(tp_1, tp_2, tp_3, tp_4);

	res = 1;
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_5 */


void regularmatching ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_6( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	regularmatching(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_6 */


void matchingrun ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5, const char * tp_6);

static int tr_7( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	const char * tp_6;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSGetString( wslp, &tp_6) ) goto L5;
	if ( ! WSNewPacket(wslp) ) goto L6;

	matchingrun(tp_1, tp_2, tp_3, tp_4, tp_5, tp_6);

	res = 1;
L6:	WSReleaseString(wslp, tp_6);
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_7 */


void findbehavior ( const char * tp_1, const char * tp_2, const char * tp_3);

static int tr_8( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSNewPacket(wslp) ) goto L3;

	findbehavior(tp_1, tp_2, tp_3);

	res = 1;
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_8 */


void singularmatching ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_9( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	singularmatching(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_9 */


void boundaryorder ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4);

static int tr_10( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSNewPacket(wslp) ) goto L4;

	boundaryorder(tp_1, tp_2, tp_3, tp_4);

	res = 1;
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_10 */


void singularexpansion ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_11( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	singularexpansion(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_11 */


void inputorder ( const char * tp_1, const char * tp_2, const char * tp_3);

static int tr_12( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSNewPacket(wslp) ) goto L3;

	inputorder(tp_1, tp_2, tp_3);

	res = 1;
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_12 */


void singulargeneral ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_13( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	singulargeneral(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_13 */


void regularintegrate ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_14( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	regularintegrate(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_14 */


void singularintegrate ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5, const char * tp_6);

static int tr_15( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	const char * tp_6;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSGetString( wslp, &tp_6) ) goto L5;
	if ( ! WSNewPacket(wslp) ) goto L6;

	singularintegrate(tp_1, tp_2, tp_3, tp_4, tp_5, tp_6);

	res = 1;
L6:	WSReleaseString(wslp, tp_6);
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_15 */


void computeregularseries ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4);

static int tr_16( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSNewPacket(wslp) ) goto L4;

	computeregularseries(tp_1, tp_2, tp_3, tp_4);

	res = 1;
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_16 */


void computesingularseries ( const char * tp_1, const char * tp_2, const char * tp_3, const char * tp_4, const char * tp_5);

static int tr_17( WSLINK wslp)
{
	int	res = 0;
	const char * tp_1;
	const char * tp_2;
	const char * tp_3;
	const char * tp_4;
	const char * tp_5;
	if ( ! WSGetString( wslp, &tp_1) ) goto L0;
	if ( ! WSGetString( wslp, &tp_2) ) goto L1;
	if ( ! WSGetString( wslp, &tp_3) ) goto L2;
	if ( ! WSGetString( wslp, &tp_4) ) goto L3;
	if ( ! WSGetString( wslp, &tp_5) ) goto L4;
	if ( ! WSNewPacket(wslp) ) goto L5;

	computesingularseries(tp_1, tp_2, tp_3, tp_4, tp_5);

	res = 1;
L5:	WSReleaseString(wslp, tp_5);
L4:	WSReleaseString(wslp, tp_4);
L3:	WSReleaseString(wslp, tp_3);
L2:	WSReleaseString(wslp, tp_2);
L1:	WSReleaseString(wslp, tp_1);

L0:	return res;
} /* tr_17 */


static struct func {
	int   f_nargs;
	int   manual;
	int   (*f_func)(WSLINK);
	const char  *f_name;
	} tramps_[18] = {
		{ 2, 0, tr_0, "diffeqcache" },
		{ 1, 0, tr_1, "clearcache" },
		{ 0, 0, tr_2, "inquirecache" },
		{ 5, 0, tr_3, "amflow" },
		{ 4, 0, tr_4, "regularexpansion" },
		{ 4, 0, tr_5, "calcrun" },
		{ 5, 0, tr_6, "regularmatching" },
		{ 6, 0, tr_7, "matchingrun" },
		{ 3, 0, tr_8, "findbehavior" },
		{ 5, 0, tr_9, "singularmatching" },
		{ 4, 0, tr_10, "boundaryorder" },
		{ 5, 0, tr_11, "singularexpansion" },
		{ 3, 0, tr_12, "inputorder" },
		{ 5, 0, tr_13, "singulargeneral" },
		{ 5, 0, tr_14, "regularintegrate" },
		{ 6, 0, tr_15, "singularintegrate" },
		{ 4, 0, tr_16, "computeregularseries" },
		{ 5, 0, tr_17, "computesingularseries" }
		};

static const char* evalstrs[] = {
	"BeginPackage[\"DESolver`\"]",
	(const char*)WSNULL,
	"Begin[\"`Private`\"]",
	(const char*)WSNULL,
	"amflow::usage = \"amflow[diffeq, pattern, bexp, method, options] ",
	".\"",
	(const char*)WSNULL,
	"regularexpansion::usage = \"regularexpansion[diffeq, bc, expansio",
	"n, options] .\"",
	(const char*)WSNULL,
	"calcrun::usage = \"calcrun[diffeq, bc, run, options] .\"",
	(const char*)WSNULL,
	"regularmatching::usage = \"regularmatching[diffeq, bc, expansion,",
	" boundary, options] .\"",
	(const char*)WSNULL,
	"matchingrun::usage = \"matchingrun[diffeq, bc, start, end, poles,",
	" options] .\"",
	(const char*)WSNULL,
	"singularmatching::usage = \"singularmatching[diffeq, bc, expansio",
	"n, boundary, options] .\"",
	(const char*)WSNULL,
	"boundaryorder::usage = \"boundaryorder[diffeq, pattern, expansion",
	", options] .\"",
	(const char*)WSNULL,
	"singularexpansion::usage = \"singularexpansion[diffeq, pattern, b",
	"oundaryexpansion, expansion, options] .\"",
	(const char*)WSNULL,
	"inputorder::usage = \"inputorder[diffeq, expansion, options] .\"",
	(const char*)WSNULL,
	"singulargeneral::usage = \"singulargeneral[diffeq, pattern, bound",
	"aryexpansion, expansion, options] .\"",
	(const char*)WSNULL,
	"regularintegrate::usage = \"regularintegrate[regser, x0, x1, x2, ",
	"options] .\"",
	(const char*)WSNULL,
	"singularintegrate::usage = \"singularintegrate[asyser, beh, x0, x",
	"1, x2, options] .\"",
	(const char*)WSNULL,
	"computeregularseries::usage = \"computeregularseries[diffeq, regs",
	"er, x0, options] .\"",
	(const char*)WSNULL,
	"computesingularseries::usage = \"computesingularseries[diffeq, as",
	"yser, beh, x0, options] .\"",
	(const char*)WSNULL,
	"End[]",
	(const char*)WSNULL,
	"EndPackage[]",
	(const char*)WSNULL,
	(const char*)WSNULL
};
#define CARDOF_EVALSTRS 18

static int definepattern_( WSLINK, char*, char*, int);

static int doevalstr_( WSLINK, int);

int  WSDoCallPacket_( WSLINK, struct func[], int);


int WSInstall( WSLINK wslp)
{
	int _res;
	_res = WSConnect(wslp);
	if (_res) _res = doevalstr_( wslp, 0);
	if (_res) _res = doevalstr_( wslp, 1);
	if (_res) _res = definepattern_(wslp, (char *)"diffeqcache[diffeq_String, options_String]", (char *)"{diffeq, options}", 0);
	if (_res) _res = definepattern_(wslp, (char *)"clearcache[name_String]", (char *)"{name}", 1);
	if (_res) _res = definepattern_(wslp, (char *)"inquirecache[]", (char *)"{}", 2);
	if (_res) _res = definepattern_(wslp, (char *)"amflow[diffeq_String, pattern_String, bexp_String, method_String, options_String]", (char *)"{diffeq, pattern, bexp, method, options}", 3);
	if (_res) _res = doevalstr_( wslp, 2);
	if (_res) _res = definepattern_(wslp, (char *)"regularexpansion[diffeq_String, bc_String, expansion_String, options_String]", (char *)"{diffeq, bc, expansion, options}", 4);
	if (_res) _res = doevalstr_( wslp, 3);
	if (_res) _res = definepattern_(wslp, (char *)"calcrun[diffeq_String, bc_String, run_String, options_String]", (char *)"{diffeq, bc, run, options}", 5);
	if (_res) _res = doevalstr_( wslp, 4);
	if (_res) _res = definepattern_(wslp, (char *)"regularmatching[diffeq_String, bc_String, expansion_String, boundary_String, options_String]", (char *)"{diffeq, bc, expansion, boundary, options}", 6);
	if (_res) _res = doevalstr_( wslp, 5);
	if (_res) _res = definepattern_(wslp, (char *)"matchingrun[diffeq_String, bc_String, start_String, end_String, poles_String, options_String]", (char *)"{diffeq, bc, start, end, poles, options}", 7);
	if (_res) _res = doevalstr_( wslp, 6);
	if (_res) _res = definepattern_(wslp, (char *)"findbehavior[diffeq_String, x1_String, options_String]", (char *)"{diffeq, x1, options}", 8);
	if (_res) _res = definepattern_(wslp, (char *)"singularmatching[diffeq_String, bc_String, expansion_String, boundary_String, options_String]", (char *)"{diffeq, bc, expansion, boundary, options}", 9);
	if (_res) _res = doevalstr_( wslp, 7);
	if (_res) _res = definepattern_(wslp, (char *)"boundaryorder[diffeq_String, pattern_String, expansion_String, options_String]", (char *)"{diffeq, pattern, expansion, options}", 10);
	if (_res) _res = doevalstr_( wslp, 8);
	if (_res) _res = definepattern_(wslp, (char *)"singularexpansion[diffeq_String, pattern_String, boundaryexpansion_String, expansion_String, options_String]", (char *)"{diffeq, pattern, boundaryexpansion, expansion, options}", 11);
	if (_res) _res = doevalstr_( wslp, 9);
	if (_res) _res = definepattern_(wslp, (char *)"inputorder[diffeq_String, expansion_String, options_String]", (char *)"{diffeq, expansion, options}", 12);
	if (_res) _res = doevalstr_( wslp, 10);
	if (_res) _res = definepattern_(wslp, (char *)"singulargeneral[diffeq_String, pattern_String, boundaryexpansion_String, expansion_String, options_String]", (char *)"{diffeq, pattern, boundaryexpansion, expansion, options}", 13);
	if (_res) _res = doevalstr_( wslp, 11);
	if (_res) _res = definepattern_(wslp, (char *)"regularintegrate[regser_String, x0_String, x1_String, x2_String, options_String]", (char *)"{regser, x0, x1, x2, options}", 14);
	if (_res) _res = doevalstr_( wslp, 12);
	if (_res) _res = definepattern_(wslp, (char *)"singularintegrate[asyser_String, beh_String, x0_String, x1_String, x2_String, options_String]", (char *)"{asyser, beh, x0, x1, x2, options}", 15);
	if (_res) _res = doevalstr_( wslp, 13);
	if (_res) _res = definepattern_(wslp, (char *)"computeregularseries[diffeq_String, regser_String, x0_String, options_String]", (char *)"{diffeq, regser, x0, options}", 16);
	if (_res) _res = doevalstr_( wslp, 14);
	if (_res) _res = definepattern_(wslp, (char *)"computesingularseries[diffeq_String, asyser_String, beh_String, x0_String, options_String]", (char *)"{diffeq, asyser, beh, x0, options}", 17);
	if (_res) _res = doevalstr_( wslp, 15);
	if (_res) _res = doevalstr_( wslp, 16);
	if (_res) _res = doevalstr_( wslp, 17);
	if (_res) _res = WSPutSymbol( wslp, "End");
	if (_res) _res = WSFlush( wslp);
	return _res;
} /* WSInstall */


int WSDoCallPacket( WSLINK wslp)
{
	return WSDoCallPacket_( wslp, tramps_, 18);
} /* WSDoCallPacket */

/******************************* begin trailer ********************************/

#ifndef EVALSTRS_AS_BYTESTRINGS
#	define EVALSTRS_AS_BYTESTRINGS 1
#endif


#if CARDOF_EVALSTRS
static int  doevalstr_( WSLINK wslp, int n)
{
	long bytesleft, bytesnow;
#if !EVALSTRS_AS_BYTESTRINGS
	long charsleft, charsnow;
#endif
	char **s, **p;
	char *t;

	s = (char **)evalstrs;
	while( n-- > 0){
		if( *s == WSNULL) break;
		while( *s++ != WSNULL){}
	}
	if( *s == WSNULL) return 0;
	bytesleft = 0;
#if !EVALSTRS_AS_BYTESTRINGS
	charsleft = 0;
#endif
	p = s;
	while( *p){
		t = *p; while( *t) ++t;
		bytesnow = t - *p;
		bytesleft += bytesnow;
#if !EVALSTRS_AS_BYTESTRINGS
		charsleft += bytesnow;
		t = *p;
		charsleft -= WSCharacterOffset( &t, t + bytesnow, bytesnow);
		/* assert( t == *p + bytesnow); */
#endif
		++p;
	}


	WSPutNext( wslp, WSTKSTR);
#if EVALSTRS_AS_BYTESTRINGS
	p = s;
	while( *p){
		t = *p; while( *t) ++t;
		bytesnow = t - *p;
		bytesleft -= bytesnow;
		WSPut8BitCharacters( wslp, bytesleft, (unsigned char*)*p, bytesnow);
		++p;
	}
#else
	WSPut7BitCount( wslp, charsleft, bytesleft);
	p = s;
	while( *p){
		t = *p; while( *t) ++t;
		bytesnow = t - *p;
		bytesleft -= bytesnow;
		t = *p;
		charsnow = bytesnow - WSCharacterOffset( &t, t + bytesnow, bytesnow);
		/* assert( t == *p + bytesnow); */
		charsleft -= charsnow;
		WSPut7BitCharacters(  wslp, charsleft, *p, bytesnow, charsnow);
		++p;
	}
#endif
	return WSError( wslp) == WSEOK;
}
#endif /* CARDOF_EVALSTRS */


static int  definepattern_( WSLINK wslp, char *patt, char *args, int func_n)
{
	WSPutFunction( wslp, "DefineExternal", (long)3);
	  WSPutString( wslp, patt);
	  WSPutString( wslp, args);
	  WSPutInteger( wslp, func_n);
	return !WSError(wslp);
} /* definepattern_ */


int WSDoCallPacket_( WSLINK wslp, struct func functable[], int nfuncs)
{
	int len;
	int n, res = 0;
	struct func* funcp;

	if( ! WSGetInteger( wslp, &n) ||  n < 0 ||  n >= nfuncs) goto L0;
	funcp = &functable[n];

	if( funcp->f_nargs >= 0
	&& ( ! WSTestHead(wslp, "List", &len)
	     || ( !funcp->manual && (len != funcp->f_nargs))
	     || (  funcp->manual && (len <  funcp->f_nargs))
	   )
	) goto L0;

	stdlink = wslp;
	res = (*funcp->f_func)( wslp);

L0:	if( res == 0)
		res = WSClearError( wslp) && WSPutSymbol( wslp, "$Failed");
	return res && WSEndPacket( wslp) && WSNewPacket( wslp);
} /* WSDoCallPacket_ */


wsapi_packet WSAnswer( WSLINK wslp)
{
	wsapi_packet pkt = 0;
	int waitResult;

	while( ! WSDone && ! WSError(wslp)
		&& (waitResult = WSWaitForLinkActivity(wslp),waitResult) &&
		waitResult == WSWAITSUCCESS && (pkt = WSNextPacket(wslp), pkt) &&
		pkt == CALLPKT)
	{
		WSAbort = 0;
		if(! WSDoCallPacket(wslp))
			pkt = 0;
	}
	WSAbort = 0;
	return pkt;
} /* WSAnswer */



/*
	Module[ { me = $ParentLink},
		$ParentLink = contents of RESUMEPKT;
		Message[ MessageName[$ParentLink, "notfe"], me];
		me]
*/


static int refuse_to_be_a_frontend( WSLINK wslp)
{
	int pkt;

	WSPutFunction( wslp, "EvaluatePacket", 1);
	  WSPutFunction( wslp, "Module", 2);
	    WSPutFunction( wslp, "List", 1);
		  WSPutFunction( wslp, "Set", 2);
		    WSPutSymbol( wslp, "me");
	        WSPutSymbol( wslp, "$ParentLink");
	  WSPutFunction( wslp, "CompoundExpression", 3);
	    WSPutFunction( wslp, "Set", 2);
	      WSPutSymbol( wslp, "$ParentLink");
	      WSTransferExpression( wslp, wslp);
	    WSPutFunction( wslp, "Message", 2);
	      WSPutFunction( wslp, "MessageName", 2);
	        WSPutSymbol( wslp, "$ParentLink");
	        WSPutString( wslp, "notfe");
	      WSPutSymbol( wslp, "me");
	    WSPutSymbol( wslp, "me");
	WSEndPacket( wslp);

	while( (pkt = WSNextPacket( wslp), pkt) && pkt != SUSPENDPKT)
		WSNewPacket( wslp);
	WSNewPacket( wslp);
	return WSError( wslp) == WSEOK;
}


int WSEvaluate( WSLINK wslp, char *s)
{
	if( WSAbort) return 0;
	return WSPutFunction( wslp, "EvaluatePacket", 1L)
		&& WSPutFunction( wslp, "ToExpression", 1L)
		&& WSPutString( wslp, s)
		&& WSEndPacket( wslp);
} /* WSEvaluate */


int WSEvaluateString( WSLINK wslp, char *s)
{
	int pkt;
	if( WSAbort) return 0;
	if( WSEvaluate( wslp, s)){
		while( (pkt = WSAnswer( wslp), pkt) && pkt != RETURNPKT)
			WSNewPacket( wslp);
		WSNewPacket( wslp);
	}
	return WSError( wslp) == WSEOK;
} /* WSEvaluateString */


WSMDEFN( void, WSDefaultHandler, ( WSLINK wslp, int message, int n))
{
	switch (message){
	case WSTerminateMessage:
		WSDone = 1;
	case WSInterruptMessage:
	case WSAbortMessage:
		WSAbort = 1;
	default:
		return;
	}
}


static int WSMain_( char **argv, char **argv_end, char *commandline)
{
	WSLINK wslp;
	int err;

	if( !stdenv)
		stdenv = WSInitialize( (WSEnvironmentParameter)WSNULL);

	if( stdenv == (WSEnvironment)WSNULL) goto R0;

	if( !stdhandler)
		stdhandler = (WSMessageHandlerObject)WSDefaultHandler;


	wslp = commandline
		? WSOpenString( stdenv, commandline, &err)
		: WSOpenArgcArgv( stdenv, (int)(argv_end - argv), argv, &err);
	if( wslp == (WSLINK)WSNULL){
		WSAlert( stdenv, WSErrorString( stdenv, err));
		goto R1;
	}

	if( stdyielder) WSSetYieldFunction( wslp, stdyielder);
	if( stdhandler) WSSetMessageHandler( wslp, stdhandler);

	if( WSInstall( wslp))
		while( WSAnswer( wslp) == RESUMEPKT){
			if( ! refuse_to_be_a_frontend( wslp)) break;
		}

	WSClose( wslp);
R1:	WSDeinitialize( stdenv);
	stdenv = (WSEnvironment)WSNULL;
R0:	return !WSDone;
} /* WSMain_ */


int WSMainString( char *commandline)
{
	return WSMain_( (charpp_ct)WSNULL, (charpp_ct)WSNULL, commandline);
}

int WSMainArgv( char** argv, char** argv_end) /* note not FAR pointers */
{   
	static char * far_argv[128];
	int count = 0;
	
	while(argv < argv_end)
		far_argv[count++] = *argv++;
		 
	return WSMain_( far_argv, far_argv + count, (charp_ct)WSNULL);

}


int WSMain( int argc, char **argv)
{
 	return WSMain_( argv, argv + argc, (char *)WSNULL);
}
 
