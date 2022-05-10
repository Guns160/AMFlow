(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
SetReductionOptions["IBPReducer" -> "Kira"];


(*configuration of the integral family*)
AMFlowInfo["Family"] = loopxtree;
AMFlowInfo["Loop"] = {l1, l2};
AMFlowInfo["Leg"] = {p1, p2};
AMFlowInfo["Conservation"] = {};
AMFlowInfo["Replacement"] = {p1^2 -> 0, p2^2 -> 0, (p1+p2)^2 -> s};
AMFlowInfo["Propagator"] = {l1^2, (l1+p1)^2, (l1+p1+p2)^2, l2^2-m1sq, (l2-p2)^2, (l2-p2-p1)^2-m2sq, (l1+l2)^2};
AMFlowInfo["Cut"] = {0,0,0,1,0,1,0};
AMFlowInfo["Numeric"] = {s -> 10, m1sq -> 1, m2sq -> 17/9};
AMFlowInfo["NThread"] = 4;


(*"Prescription" \[Rule] Automatic, by default, which means all propgators has i0+ prescription*)
(*by setting this option to {-1, 1}, propagators containing l1 will have i0- prescription and those containing l2 will have i0+ prescription*)
(*propagators containing l1 and l2 simultaneously will also have i0- prescription*)
SetAMFOptions["Prescription" -> {-1, 1}]


(*evaluate given integrals with given precision goal up to given eps order*)
(*values of masters are also included*)
integrals = {j[loopxtree,1,2,1,1,1,1,1]};
precision = 20;
order = 4;
sol1 = SolveIntegrals[integrals, precision, order];
Put[sol1, FileNameJoin[{current, "sol1"}]];


(*by setting this option to {1,1}, which is exactly the same as Automatic in this problem, we will return to the usual case*)
SetAMFOptions["Prescription" -> {1, 1}]


(*evaluate given integrals with given precision goal up to given eps order*)
(*values of masters are also included*)
integrals = {j[loopxtree,1,2,1,1,1,1,1]};
precision = 20;
order = 4;
sol2 = SolveIntegrals[integrals, precision, order];
Put[sol2, FileNameJoin[{current, "sol2"}]];


(*the two solutions are complex conjugate of each other*)
Re@Coefficient[Values[sol1], eps, 0]-Re@Coefficient[Values[sol2], eps, 0]
Im@Coefficient[Values[sol1], eps, 0]+Im@Coefficient[Values[sol2], eps, 0]


Quit[];
