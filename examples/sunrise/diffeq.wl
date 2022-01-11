(* ::Package:: *)

(*ensure that you have executed run.wl before running this one*)


(*load the package DESolver.m, which is designed for solving differential equations numerically*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "diffeq_solver/DESolver.m"}]];


(*get the 'amplitude'*)
amp = j[sunrise,1,1,1,-3,0]/.Get[FileNameJoin[{current, "redtable"}]]/.eps->10^-4;
amp = Collect[amp, _j, Together]


(*get from file the differential equation with respect to s*)
(*NOTE: the differential variable must be replaced by eta*)
{master, diffeq} = Get[FileNameJoin[{current, "diffeq"}]]/.{s -> eta, eps -> 10^-4}//Together;


(*values at the starting point s = 100*)
boundary = Get[FileNameJoin[{current, "sol1"}]];
boundary = (master/.boundary)[[All,1]];


(*values at the checking point s = 50*)
check = Get[FileNameJoin[{current, "sol2"}]];
check = (master/.check)[[All,1]];


(*necessary, set the default options for numerical solving*)
SetDefaultOptions[];


(*define a system, where 100 means the boundary point s = 100*)
LoadSystem[system, diffeq, boundary, 100];


(*get the list of poles of this differential equation*)
polelist = GetPoles[DE[system]]


(*define a path for continuation from s=100 to s=50*)
run = RunSegment[polelist, 100, 50]


(*run on regular points*)
RegularRun[system, run];


(*get current values of integrals*)
value = BC[system];


(*relative error*)
(value-check)/(value+check)//Abs//Max


(*define a path for continuation from s=50 to s=13*)
run2 = RunSegment[polelist, 50, 13]


RegularRun[system, run2];


(*we aim to expand at s = 9, but the program can only do it at 0, so a transformation is needed*)
LoadSystem[trans, DE[system]/.{eta -> eta+9}, BC[system], P[system]-9];


(*perform the expansion*)
SolveAsyExp[trans];


(*the expansion near s = 9*)
ampcoe = Normal[CoefficientArrays[amp, master][[2]]]/.{s -> eta+9}//Together;
asyexp = PlusAsyExp@MapThread[TimesAsyExp, {ampcoe, AsyExp[trans]}];
expansion = Total[EvaluateAsymptoticExpansion[#, s-9]&/@ asyexp];
Put[expansion, FileNameJoin[{current, "expansion"}]];


(*clear the system and release some RAM*)
ClearSystem[trans];


(*clear the system and release some RAM*)
ClearSystem[system];


Quit[];
