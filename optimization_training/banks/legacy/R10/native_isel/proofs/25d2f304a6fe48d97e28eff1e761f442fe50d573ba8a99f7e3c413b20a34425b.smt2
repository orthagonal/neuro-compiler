(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv56 32)) (_ bv56 64)))))
(check-sat)
