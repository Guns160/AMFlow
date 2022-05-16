(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
(*if "FiniteFlow+LiteRed" is used, then it would be better to turn off the symmetry among external momenta for this example*)
SetReductionOptions["IBPReducer" -> "Kira"];
(*SetReducerOptions["EMSymmetry" -> False];*)


(*configuration of the integral family*)
AMFlowInfo["Family"] = loopxloop;
AMFlowInfo["Loop"] = {l1, l2, q};
AMFlowInfo["Leg"] = {p1, p2};
AMFlowInfo["Conservation"] = {};
AMFlowInfo["Replacement"] = {p1^2 -> 0, p2^2 -> 0, (p1+p2)^2 -> s};
AMFlowInfo["Propagator"] = {l1^2, (l1+p1)^2, (l1+p1+p2)^2, (l1+q)^2, l2^2, (l2-p2)^2, (l2-p2-p1)^2, (l2-q)^2, q^2-msq, (p1+p2-q)^2-msq, (l1-l2)^2, (p1-q)^2};
AMFlowInfo["Cut"] = {0,0,0,0,0,0,0,0,1,1,0,0};
AMFlowInfo["Numeric"] = {s -> 10, msq -> 1};
AMFlowInfo["NThread"] = 4;


(*"Prescription" \[Rule] Automatic, by default, which means all propgators has i0+ prescription*)
(*"Prescription" can be a list with equal length to AMFlowInfo["Loop"], and the elements can be -1, 1, or 0 *)
(*by setting "Prescription" to {1, -1, 0}, propagators containing l1 will have i0+ prescription, propagators containing l2 will have i0- prescription and propgators containing only q will have no prescription at all*)
(*"LoopMode" is usually needed in these problems to identify propgators with different prescription*)
SetAMFOptions["Prescription" -> {1, -1, 0}, "AMFMode" -> "LoopMode"];


(*evaluate given integrals with given precision goal up to given eps order*)
(*values of masters are also included*)
integrals = {j[loopxloop,1,0,1,1,1,0,1,1,1,1,0,0]};
precision = 20;
order = 6;
sol1 = SolveIntegrals[integrals, precision, order];
Put[sol1, FileNameJoin[{current, "sol1"}]];


(*evaluate again with totally opposite prescription*)
SetAMFOptions["Prescription" -> {-1, 1, 0}]


(*evaluate given integrals with given precision goal up to given eps order*)
(*values of masters are also included*)
sol2 = SolveIntegrals[integrals, precision, order];
Put[sol2, FileNameJoin[{current, "sol2"}]];


(*the two solutions are complex conjugate of each other*)
Re@Coefficient[Values[sol1], eps, 0]-Re@Coefficient[Values[sol2], eps, 0]
Im@Coefficient[Values[sol1], eps, 0]+Im@Coefficient[Values[sol2], eps, 0]


Quit[];
