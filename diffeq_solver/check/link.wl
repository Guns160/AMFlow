(* ::Package:: *)

(* AMFlow Link Check Script *)
(* Tests that the WSTP link binary is functional *)

current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
SetDirectory[current];

(* Load the DESolver package *)
Get["../DESolver.m"];

(* Load the link *)
linkPath = "../link";
If[!FileExistsQ[linkPath],
  Print["ERROR: Link file not found at: ", linkPath];
  Exit[1]
];

(* Set up AMFlow *)
SetDefaultOptions[];
SetGlobalOptions["WorkingPre"->72,"Solver"->"CPP","SilentMode"->True];
SetExpansionOptions["XOrder"->100];

(* Load the differential equation *)
diffeq=Get[FileNameJoin[{current,"desolver","diffeq"}]];
rep={eps->101/99900};
diffeq=diffeq/.rep//Together;

(* Set up boundary conditions *)
bcs={{99799/99900->-Gamma[-99799/99900],-1->0,99799/99900->0},{-1->0,-(101/99900)->0},
{0->990.533911091854573022541329683279072453020143558785228112471578067039352`72.- 1.05232730751837194680547801347667333382130522589359947872720218374015136`72.*^-48 I,
0->0,-(101/99900)->0},{-1->0,-(100001/99900)->0},{-1->0,-(199901/99900)->0}};

(* Run AMFlow with C++ solver *)
time = AbsoluteTiming[resC=AMFlow[diffeq,bcs];][[1]];
Print["AMFlow C++ computation took ", time, " seconds"];


(* Verify we got results *)
If[resC === $Failed || resC === Null,
  Print["ERROR: AMFlow computation failed"];
  Exit[1]
];

Print["AMFlow C++ computation completed successfully"];
(*Print["First few results: ", N[resC]];*)

Exit[0]
