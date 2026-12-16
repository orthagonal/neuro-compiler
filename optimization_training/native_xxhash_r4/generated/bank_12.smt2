(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 32))
(assert (not (= (bvadd (bvadd v0 (_ bv2654435761 32)) (_ bv2246822519 32)) (bvadd v0 (_ bv606290984 32)))))
(check-sat)
