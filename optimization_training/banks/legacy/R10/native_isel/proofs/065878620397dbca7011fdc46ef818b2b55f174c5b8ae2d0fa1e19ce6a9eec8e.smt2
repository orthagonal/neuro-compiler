(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv3 32)) (_ bv3 64)))))
(check-sat)
