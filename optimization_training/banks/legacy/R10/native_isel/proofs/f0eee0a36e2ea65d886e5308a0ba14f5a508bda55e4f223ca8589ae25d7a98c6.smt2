(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (bvsub (_ bv64 32) (_ bv23 32))) (_ bv41 64)))))
(check-sat)
