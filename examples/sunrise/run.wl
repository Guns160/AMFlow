(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
SetReductionOptions["IBPReducer" -> "Kira"];


(*configuration of the integral family*)
AMFlow["Family"] = sunrise;
AMFlow["Loop"] = {l1,l2};
AMFlow["Leg"] = {p};
AMFlow["Conservation"] = {};
AMFlow["Replacement"] = {p^2 -> s};
AMFlow["Propagator"] = {l1^2-msq, l2^2-msq, -msq+(l1+l2+p)^2, (l1-p)^2, (l2-p)^2};
AMFlow["Cut"] = {0, 0, 0, 0, 0};
AMFlow["Numeric"] = {msq -> 1};
AMFlow["NThread"] = 4;


(*reduce target integrals to preferred master integrals*)
(*if there is no preferred master integrals, simply input with {}*)
target = {j[sunrise, 1,1,1,-3,0]};
preferred = {j[sunrise,2,1,1,0,0]};
{masters, rules} = BlackBoxReduce[target, preferred];
reduction = Thread[Keys[rules] -> Values[rules] . masters];
Put[reduction, FileNameJoin[{current, "redtable"}]];


(*construct differential equations for master integrals*)
{mastersde, vars, diffeq} = BlackBoxDiffeq[masters, {s}];
Put[{mastersde, diffeq[[1]]}, FileNameJoin[{current, "diffeq"}]];


(*perform auxiliary mass flow to obtain boundary conditions*)
AMFlow["Numeric"] = {s -> 100, msq -> 1};
epslist = {10^-4};
sol1 = BlackBoxAMFlow[masters, epslist];
Put[sol1, FileNameJoin[{current, "sol1"}]];


(*compute at another point*)
AMFlow["Numeric"] = {s -> 50, msq -> 1};
epslist = {10^-4};
sol2 = BlackBoxAMFlow[masters, epslist];
Put[sol2, FileNameJoin[{current, "sol2"}]];


Quit[];
