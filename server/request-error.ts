/** An error that is the caller's fault, with an HTTP status. */
export class RequestError extends Error {
  constructor(readonly statusCode: number, message: string) { super(message); }
}
